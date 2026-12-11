using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Net;
using System.Security.Cryptography;
using System.Text;
using Microsoft.Win32;

namespace MidgardPatcher {
    public enum EnglishPatchMode {
        DownloadGitHub = 0,
        LocalFile = 1,
        Skip = 2
    }

    public class PatchOptions {
        public string IsoPath;
        public string ExistingDir;
        public string OutDir;
        public string V12UpdateDir;
        public bool SkipV12;
        public EnglishPatchMode EnMode;
        public string EnLocalPath;
        public bool EnableLocalMusic;
        public bool InstallDgVoodoo;
        public bool SetXpCompat;
        public string DgVoodooResolution;

        public PatchOptions() {
            EnMode = EnglishPatchMode.DownloadGitHub;
            EnableLocalMusic = true;
            InstallDgVoodoo = true;
            SetXpCompat = false;
            DgVoodooResolution = "max_4_3";
        }
    }

    public class FolderState {
        public bool Exists;
        public bool HasGame00;
        public string ExePath;
        public string ExeName;
        public string ExeSha256;
        public string BaseVersion;
        public bool HasLocalMusicPatch;
        public int BgmCount;
        public bool HasD3drm;
        public bool HasDgVoodoo;

        public string Describe() {
            if (!Exists) return "";
            if (!HasGame00 && string.IsNullOrEmpty(ExePath)) return "";
            if (string.IsNullOrEmpty(ExePath)) return "Game data found (no Midgard.exe / Midgard-en.exe).";
            StringBuilder sb = new StringBuilder();
            sb.Append(ExeName);
            sb.Append(" (");
            sb.Append(BaseVersion);
            if (HasLocalMusicPatch) sb.Append(" + LocalMusic");
            sb.Append(")");
            sb.Append(string.Format(" | BGM tracks: {0}", BgmCount));
            sb.Append(HasD3drm ? " | D3DRM: OK" : " | D3DRM: Missing");
            sb.Append(HasDgVoodoo ? " | dgVoodoo2: OK" : " | dgVoodoo2: Missing");
            return sb.ToString();
        }
    }

    public static class PatchPipeline {
        public const string ISO_JP_V10_SHA256 = "42e49e699557433d87178973cdbfdb583c1669bc7c5b102927e028109def4d6c";
        public const string EXE_JP_V10_SHA256 = "3a32c9dd48bfefde2606cb29723d768c443f5b9d8f60a5b5e007006e64698244";
        public const string EXE_JP_V12_SHA256 = "03322c2739419e06178c8cbc7b61b6181c2c69fa0120a77519a007858ec12221";
        public const string EXE_EN_V12_SHA256 = "b6d6d02b1a0e2bfdbe9a8402962468b755fd4f354147df896763ae1fefcd59c2";
        public const string GITHUB_EN_ZIP_URL = "https://github.com/Eight-Mansions/MidgardBaroque/releases/download/V1.1/Midgard_Eng_V1.1.zip";

        private static readonly byte[] NOCD_ORIG_16 = {
            0xc6, 0x05, 0x34, 0x5f, 0xa5, 0x01, 0x00, 0xc7,
            0x45, 0xfc, 0x00, 0x00, 0x00, 0x00, 0xeb, 0x09
        };

        private static readonly byte[] NOCD_PATCH_30 = {
            0x68, 0x84, 0xa2, 0x57, 0x00,
            0xe8, 0xc5, 0x01, 0x00, 0x00,
            0x83, 0xc4, 0x04,
            0x50,
            0x68, 0x34, 0x5f, 0xa5, 0x01,
            0xff, 0x15, 0x5c, 0x21, 0x45, 0x00,
            0xe9, 0xba, 0x00, 0x00, 0x00
        };

        public static string ComputeSha256File(string path) {
            using (FileStream fs = File.OpenRead(path))
            using (SHA256 sha = SHA256.Create()) {
                return BytesToHex(sha.ComputeHash(fs));
            }
        }

        public static string ComputeSha256Bytes(byte[] data) {
            using (SHA256 sha = SHA256.Create()) {
                return BytesToHex(sha.ComputeHash(data));
            }
        }

        private static string BytesToHex(byte[] b) {
            StringBuilder sb = new StringBuilder(b.Length * 2);
            for (int i = 0; i < b.Length; i++) sb.Append(b[i].ToString("x2"));
            return sb.ToString();
        }

        private static bool BytesEqualAt(byte[] buf, int offset, byte[] pattern) {
            if (buf.Length < offset + pattern.Length) return false;
            for (int i = 0; i < pattern.Length; i++) {
                if (buf[offset + i] != pattern[i]) return false;
            }
            return true;
        }

        public static FolderState DetectFolderState(string dir) {
            FolderState st = new FolderState();
            if (string.IsNullOrEmpty(dir) || !Directory.Exists(dir)) return st;
            st.Exists = true;
            st.HasGame00 = File.Exists(Path.Combine(dir, "game00.dat"));
            st.HasD3drm = File.Exists(Path.Combine(dir, "D3DRM.DLL"));
            st.HasDgVoodoo = File.Exists(Path.Combine(dir, "DDraw.dll")) &&
                             File.Exists(Path.Combine(dir, "D3DImm.dll"));

            string musicDir = Path.Combine(dir, "music");
            if (Directory.Exists(musicDir)) {
                string[] wavs = Directory.GetFiles(musicDir, "*.wav");
                st.BgmCount = wavs.Length;
            }

            string enExe = Path.Combine(dir, "Midgard-en.exe");
            string jpExe = Path.Combine(dir, "Midgard.exe");
            if (File.Exists(enExe)) {
                st.ExePath = enExe;
                st.ExeName = "Midgard-en.exe";
            } else if (File.Exists(jpExe)) {
                st.ExePath = jpExe;
                st.ExeName = "Midgard.exe";
            }

            if (!string.IsNullOrEmpty(st.ExePath)) {
                byte[] bytes = File.ReadAllBytes(st.ExePath);
                st.ExeSha256 = ComputeSha256Bytes(bytes);
                st.HasLocalMusicPatch = BytesEqualAt(bytes, 0x4574A, NOCD_PATCH_30);

                if (st.ExeSha256 == EXE_JP_V10_SHA256) st.BaseVersion = "JP v1.0";
                else if (st.ExeSha256 == EXE_JP_V12_SHA256) st.BaseVersion = "JP v1.2";
                else if (st.ExeSha256 == EXE_EN_V12_SHA256) st.BaseVersion = "EN v1.2";
                else if (st.HasLocalMusicPatch && bytes.Length == 1609728) st.BaseVersion = "EN v1.2";
                else if (st.HasLocalMusicPatch && bytes.Length == 1576960) st.BaseVersion = "JP v1.2";
                else if (st.HasLocalMusicPatch && bytes.Length == 1554432) st.BaseVersion = "JP v1.0";
                else st.BaseVersion = "Custom/Unknown";
            }

            return st;
        }

        private static bool ShouldSkipCopiedFile(string name) {
            return string.Equals(name, "Thumbs.db", StringComparison.OrdinalIgnoreCase) ||
                   string.Equals(name, "uninst.exe", StringComparison.OrdinalIgnoreCase) ||
                   string.Equals(name, "DeIsL1.isu", StringComparison.OrdinalIgnoreCase) ||
                   string.Equals(name, "_DEISREG.ISR", StringComparison.OrdinalIgnoreCase) ||
                   string.Equals(name, "_ISREG32.DLL", StringComparison.OrdinalIgnoreCase);
        }

        private static void CopyDirectoryFiltered(string srcDir, string dstDir) {
            Directory.CreateDirectory(dstDir);
            string[] files = Directory.GetFiles(srcDir);
            for (int i = 0; i < files.Length; i++) {
                string fn = Path.GetFileName(files[i]);
                if (ShouldSkipCopiedFile(fn)) continue;
                string target = Path.Combine(dstDir, fn);
                if (string.Equals(fn, "player.dat", StringComparison.OrdinalIgnoreCase) && File.Exists(target)) {
                    continue;
                }
                File.Copy(files[i], target, true);
            }
            string[] dirs = Directory.GetDirectories(srcDir);
            for (int i = 0; i < dirs.Length; i++) {
                string dn = Path.GetFileName(dirs[i]);
                CopyDirectoryFiltered(dirs[i], Path.Combine(dstDir, dn));
            }
        }

        public static bool IsArchiveFile(string path) {
            if (string.IsNullOrEmpty(path)) return false;
            return path.EndsWith(".zip", StringComparison.OrdinalIgnoreCase) ||
                   path.EndsWith(".rar", StringComparison.OrdinalIgnoreCase) ||
                   path.EndsWith(".7z", StringComparison.OrdinalIgnoreCase);
        }

        private static bool RunExternalExtractor(string exePath, string args, out string errText) {
            errText = "";
            if (string.IsNullOrEmpty(exePath) || !File.Exists(exePath)) return false;
            ProcessStartInfo psi = new ProcessStartInfo(exePath, args);
            psi.UseShellExecute = false;
            psi.CreateNoWindow = true;
            psi.RedirectStandardOutput = true;
            psi.RedirectStandardError = true;
            using (Process proc = Process.Start(psi)) {
                string stdout = proc.StandardOutput.ReadToEnd();
                string stderr = proc.StandardError.ReadToEnd();
                proc.WaitForExit();
                errText = string.IsNullOrEmpty(stderr) ? stdout : stderr;
                return proc.ExitCode == 0;
            }
        }

        public static void ExtractArchiveToDir(string archivePath, string destDir, Action<string> log, Action<int, string> progress) {
            Directory.CreateDirectory(destDir);
            if (archivePath.EndsWith(".zip", StringComparison.OrdinalIgnoreCase)) {
                using (FileStream fs = File.OpenRead(archivePath))
                using (ZipArchive za = new ZipArchive(fs, ZipArchiveMode.Read)) {
                    int total = Math.Max(1, za.Entries.Count);
                    int idx = 0;
                    string fullDestRoot = Path.GetFullPath(destDir);
                    foreach (ZipArchiveEntry entry in za.Entries) {
                        idx++;
                        if (string.IsNullOrEmpty(entry.Name)) continue;
                        string outPath = Path.GetFullPath(Path.Combine(destDir, entry.FullName));
                        if (!outPath.StartsWith(fullDestRoot, StringComparison.OrdinalIgnoreCase)) {
                            throw new InvalidDataException("Unsafe archive entry path: " + entry.FullName);
                        }
                        if (progress != null) {
                            progress(5 + (idx * 25) / total, "Unpacking " + Path.GetFileName(archivePath) + ": " + entry.Name);
                        }
                        Directory.CreateDirectory(Path.GetDirectoryName(outPath));
                        using (Stream es = entry.Open())
                        using (FileStream outFs = File.Create(outPath)) {
                            es.CopyTo(outFs);
                        }
                    }
                }
                return;
            }

            if (progress != null) {
                progress(12, "Extracting archive " + Path.GetFileName(archivePath) + "...");
            }
            string lastErr = "";

            string tarExe = Path.Combine(Environment.SystemDirectory, "tar.exe");
            if (File.Exists(tarExe)) {
                string tarArgs = string.Format("-xf \"{0}\" -C \"{1}\"", archivePath, destDir);
                if (RunExternalExtractor(tarExe, tarArgs, out lastErr)) {
                    log("[Archive] Extracted " + Path.GetFileName(archivePath) + " via Windows tar.");
                    return;
                }
            }

            string pf = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles);
            string pf86 = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
            string[] sevenZPaths = {
                Path.Combine(pf, "7-Zip", "7z.exe"),
                Path.Combine(pf86, "7-Zip", "7z.exe")
            };
            for (int i = 0; i < sevenZPaths.Length; i++) {
                if (File.Exists(sevenZPaths[i])) {
                    string args7z = string.Format("x \"{0}\" -o\"{1}\" -y", archivePath, destDir);
                    if (RunExternalExtractor(sevenZPaths[i], args7z, out lastErr)) {
                        log("[Archive] Extracted " + Path.GetFileName(archivePath) + " via 7-Zip.");
                        return;
                    }
                }
            }

            string unrar = Path.Combine(pf, "WinRAR", "UnRAR.exe");
            if (File.Exists(unrar)) {
                string argsRar = string.Format("x -o+ \"{0}\" \"{1}\\\\\"", archivePath, destDir.TrimEnd('\\'));
                if (RunExternalExtractor(unrar, argsRar, out lastErr)) {
                    log("[Archive] Extracted " + Path.GetFileName(archivePath) + " via UnRAR.");
                    return;
                }
            }

            throw new InvalidDataException(
                "Could not extract " + Path.GetFileName(archivePath) +
                ". Windows tar / 7-Zip / WinRAR could not unpack it" +
                (string.IsNullOrEmpty(lastErr) ? "." : (": " + lastErr.Trim())));
        }

        private static string FindFileRecursive(string rootDir, string fileName) {
            string[] files = Directory.GetFiles(rootDir, "*", SearchOption.AllDirectories);
            for (int i = 0; i < files.Length; i++) {
                if (string.Equals(Path.GetFileName(files[i]), fileName, StringComparison.OrdinalIgnoreCase)) {
                    return files[i];
                }
            }
            return null;
        }

        private static string FindFirstIsoRecursive(string rootDir) {
            string[] files = Directory.GetFiles(rootDir, "*.iso", SearchOption.AllDirectories);
            return (files.Length > 0) ? files[0] : null;
        }

        private static byte[] DownloadBytesWithProgress(string url, Action<string> log, Action<int, string> progress, int pctStart, int pctSpan) {
            ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;
            log("[Download] Fetching " + url + " ...");
            HttpWebRequest req = (HttpWebRequest)WebRequest.Create(url);
            req.UserAgent = "MidgardPatcher/1.0";
            req.Timeout = 30000;
            using (HttpWebResponse resp = (HttpWebResponse)req.GetResponse())
            using (Stream s = resp.GetResponseStream())
            using (MemoryStream ms = new MemoryStream()) {
                long total = resp.ContentLength;
                byte[] buf = new byte[16384];
                long received = 0;
                int r;
                while ((r = s.Read(buf, 0, buf.Length)) > 0) {
                    ms.Write(buf, 0, r);
                    received += r;
                    if (progress != null) {
                        if (total > 0) {
                            int pct = pctStart + (int)((received * pctSpan) / total);
                            progress(pct, string.Format("Downloading... {0:N0} KB / {1:N0} KB", received / 1024, total / 1024));
                        } else {
                            progress(pctStart + pctSpan / 2, string.Format("Downloading... {0:N0} KB", received / 1024));
                        }
                    }
                }
                byte[] data = ms.ToArray();
                log(string.Format("[Download] Received {0:N0} bytes.", data.Length));
                return data;
            }
        }

        private static byte[] ReadZipEntryBytes(byte[] zipBytes, string entryName) {
            using (MemoryStream ms = new MemoryStream(zipBytes))
            using (ZipArchive za = new ZipArchive(ms, ZipArchiveMode.Read)) {
                foreach (ZipArchiveEntry entry in za.Entries) {
                    if (string.Equals(Path.GetFileName(entry.FullName), entryName, StringComparison.OrdinalIgnoreCase)) {
                        using (Stream es = entry.Open())
                        using (MemoryStream outMs = new MemoryStream()) {
                            es.CopyTo(outMs);
                            return outMs.ToArray();
                        }
                    }
                }
            }
            throw new FileNotFoundException("Patch file not found inside archive: " + entryName);
        }

        private static void ImportIsoPath(string isoPath, string fullOut, bool extractMusic, Action<string> log, Action<int, string> progress) {
            Action<int, string> report = delegate(int pct, string msg) {
                if (progress != null) progress(pct, msg);
            };
            FolderState state = DetectFolderState(fullOut);

            report(5, "Verifying ISO SHA-256...");
            string isoSha = ComputeSha256File(isoPath);
            if (isoSha == ISO_JP_V10_SHA256) {
                log("[ISO] Verified Midgard_JP.iso SHA-256.");
            } else {
                log("[ISO] Warning: ISO SHA-256 (" + isoSha + ") differs from known Midgard_JP.iso; proceeding.");
            }

            bool needCore = !state.HasGame00 || string.IsNullOrEmpty(state.ExePath);
            bool needD3drm = !state.HasD3drm;
            bool needMusic = extractMusic && state.BgmCount < 18;

            if (needCore || needD3drm || needMusic) {
                IsoAndIS3.ExtractFromIso(isoPath, fullOut, needCore, needD3drm, needMusic, log, progress);
            } else {
                log("[ISO] Core assets, D3DRM.DLL, and BGM tracks already present — skipping extraction.");
                report(100, "All ISO assets already present.");
            }
        }

        private static void ImportUnpackedFolder(string srcDir, string fullOut, Action<string> log, Action<int, string> progress) {
            string g00 = FindFileRecursive(srcDir, "game00.dat");
            string rootGameDir = !string.IsNullOrEmpty(g00) ? Path.GetDirectoryName(g00) : srcDir;
            string existingFull = Path.GetFullPath(rootGameDir);
            if (!string.Equals(existingFull, fullOut, StringComparison.OrdinalIgnoreCase)) {
                if (progress != null) progress(35, "Copying unpacked game files to Build Folder...");
                log("[Source] Copying unpacked folder to " + fullOut + " ...");
                CopyDirectoryFiltered(existingFull, fullOut);
            } else {
                log("[Source] Operating in-place on Build Folder: " + fullOut);
            }
            IsoAndIS3.EnsureGameDirs(fullOut);
            if (progress != null) progress(100, "Source folder ready.");
        }

        public static void Step1PrepareSource(string sourcePath, string existingDir, string outDir, bool extractMusic, Action<string> log, Action<int, string> progress) {
            Action<int, string> report = delegate(int pct, string msg) {
                if (progress != null) progress(pct, msg);
            };

            if (string.IsNullOrEmpty(outDir)) {
                throw new ArgumentException("Build folder is required.");
            }
            string fullOut = Path.GetFullPath(outDir);

            bool hasSourceFile = !string.IsNullOrEmpty(sourcePath) && File.Exists(sourcePath);
            bool hasSourceDir = !string.IsNullOrEmpty(sourcePath) && Directory.Exists(sourcePath);
            bool hasExistingDir = !string.IsNullOrEmpty(existingDir) && Directory.Exists(existingDir);

            if (!hasSourceFile && !hasSourceDir && !hasExistingDir) {
                throw new ArgumentException("Point to a Midgard ISO, archive (.zip/.rar/.7z), or unpacked game folder.");
            }

            if (hasExistingDir) {
                ImportUnpackedFolder(existingDir, fullOut, log, progress);
            }

            if (hasSourceDir) {
                string g00 = FindFileRecursive(sourcePath, "game00.dat");
                if (!string.IsNullOrEmpty(g00)) {
                    ImportUnpackedFolder(Path.GetDirectoryName(g00), fullOut, log, progress);
                } else {
                    string foundIso = FindFirstIsoRecursive(sourcePath);
                    if (string.IsNullOrEmpty(foundIso)) {
                        throw new FileNotFoundException("Neither game00.dat nor an .iso file was found inside: " + sourcePath);
                    }
                    ImportIsoPath(foundIso, fullOut, extractMusic, log, progress);
                }
                return;
            }

            if (hasSourceFile) {
                if (sourcePath.EndsWith(".iso", StringComparison.OrdinalIgnoreCase)) {
                    ImportIsoPath(sourcePath, fullOut, extractMusic, log, progress);
                    return;
                }
                if (IsArchiveFile(sourcePath)) {
                    string tmpDir = Path.Combine(Path.GetTempPath(), "MidgardSrc_" + Guid.NewGuid().ToString("N"));
                    try {
                        ExtractArchiveToDir(sourcePath, tmpDir, log, progress);
                        string foundIso = FindFirstIsoRecursive(tmpDir);
                        if (!string.IsNullOrEmpty(foundIso)) {
                            log("[Archive] Found ISO inside archive: " + Path.GetFileName(foundIso));
                            ImportIsoPath(foundIso, fullOut, extractMusic, log, progress);
                        } else {
                            string g00 = FindFileRecursive(tmpDir, "game00.dat");
                            if (string.IsNullOrEmpty(g00)) {
                                throw new InvalidDataException("Archive does not contain an .iso or unpacked Midgard game00.dat.");
                            }
                            log("[Archive] Found unpacked game folder inside archive.");
                            ImportUnpackedFolder(Path.GetDirectoryName(g00), fullOut, log, progress);
                        }
                    } finally {
                        if (Directory.Exists(tmpDir)) {
                            try { Directory.Delete(tmpDir, true); } catch { }
                        }
                    }
                    return;
                }
                throw new InvalidDataException("Unsupported source file type: " + Path.GetFileName(sourcePath));
            }
        }

        public static void Step2ApplyV12(string v12Path, string outDir, Action<string> log, Action<int, string> progress) {
            Action<int, string> report = delegate(int pct, string msg) {
                if (progress != null) progress(pct, msg);
            };

            string fullOut = Path.GetFullPath(outDir);
            FolderState state = DetectFolderState(fullOut);
            if (state.BaseVersion == "JP v1.2" || state.BaseVersion == "EN v1.2") {
                log("[v1.2] Target is already v1.2 (" + state.BaseVersion + ") — skipping.");
                report(100, "Already on v1.2.");
                return;
            }
            if (string.IsNullOrEmpty(v12Path)) {
                throw new ArgumentException("Point to the v1.2 patch (.zip / .rar / .7z / folder), or click Skip.");
            }

            string[] targetNames = { "Midgard.exe", "eaxlogo.BMP", "Fp_08C.bmp", "Twinkle.BMP" };
            string tmpDir = null;
            string searchDir = v12Path;

            try {
                if (File.Exists(v12Path)) {
                    if (!IsArchiveFile(v12Path)) {
                        throw new InvalidDataException("Unsupported v1.2 patch file type: " + Path.GetFileName(v12Path));
                    }
                    tmpDir = Path.Combine(Path.GetTempPath(), "MidgardV12_" + Guid.NewGuid().ToString("N"));
                    ExtractArchiveToDir(v12Path, tmpDir, log, progress);
                    searchDir = tmpDir;
                } else if (!Directory.Exists(v12Path)) {
                    throw new DirectoryNotFoundException("v1.2 patch path not found: " + v12Path);
                }

                string dstTexDir = Path.Combine(fullOut, "Texture");
                Directory.CreateDirectory(dstTexDir);
                bool copiedAny = false;

                for (int i = 0; i < targetNames.Length; i++) {
                    string name = targetNames[i];
                    report(40 + ((i + 1) * 55) / targetNames.Length, "Applying " + name + "...");
                    string found = FindFileRecursive(searchDir, name);
                    if (!string.IsNullOrEmpty(found)) {
                        string dest = string.Equals(name, "Midgard.exe", StringComparison.OrdinalIgnoreCase)
                            ? Path.Combine(fullOut, "Midgard.exe")
                            : Path.Combine(dstTexDir, name);
                        File.Copy(found, dest, true);
                        log("  Updated " + (string.Equals(name, "Midgard.exe", StringComparison.OrdinalIgnoreCase) ? name : ("Texture\\" + name)));
                        copiedAny = true;
                    }
                }

                if (!copiedAny) {
                    throw new InvalidDataException("No v1.2 Midgard.exe or Texture files found in " + v12Path);
                }
                report(100, "v1.2 update applied!");
            } finally {
                if (!string.IsNullOrEmpty(tmpDir) && Directory.Exists(tmpDir)) {
                    try { Directory.Delete(tmpDir, true); } catch { }
                }
            }
        }

        public static void Step3ApplyEnglish(string outDir, EnglishPatchMode mode, string localPatchPath, Action<string> log, Action<int, string> progress) {
            Action<int, string> report = delegate(int pct, string msg) {
                if (progress != null) progress(pct, msg);
            };

            if (mode == EnglishPatchMode.Skip) {
                log("[English] Skipped by user.");
                report(100, "Skipped.");
                return;
            }

            string fullOut = Path.GetFullPath(outDir);
            FolderState state = DetectFolderState(fullOut);
            if (state.ExeName == "Midgard-en.exe" || state.BaseVersion == "EN v1.2") {
                log("[English] Midgard-en.exe is already present — skipping translation step.");
                report(100, "Already translated (Midgard-en.exe present).");
                return;
            }

            string jpExePath = Path.Combine(fullOut, "Midgard.exe");
            if (!File.Exists(jpExePath)) {
                throw new FileNotFoundException("Midgard.exe not found in " + fullOut + " for English patching.");
            }

            report(5, "Detecting Midgard.exe version...");
            byte[] jpBytes = File.ReadAllBytes(jpExePath);
            string jpSha = ComputeSha256Bytes(jpBytes);
            string xdeltaName;
            if (jpSha == EXE_JP_V10_SHA256) {
                xdeltaName = "Midgard_JP1.0.exe.xdelta";
            } else if (jpSha == EXE_JP_V12_SHA256) {
                xdeltaName = "Midgard_JP1.2.exe.xdelta";
            } else {
                throw new InvalidDataException(
                    "Midgard.exe SHA-256 (" + jpSha + ") does not match unmodified JP v1.0 or JP v1.2. " +
                    "If it was already patched, click Skip.");
            }
            log("[English] Detected " + (jpSha == EXE_JP_V10_SHA256 ? "JP v1.0" : "JP v1.2") + " (" + xdeltaName + ").");

            byte[] patchBytes;
            if (mode == EnglishPatchMode.DownloadGitHub) {
                byte[] zipBytes = DownloadBytesWithProgress(GITHUB_EN_ZIP_URL, log, progress, 10, 60);
                report(75, "Extracting " + xdeltaName + "...");
                patchBytes = ReadZipEntryBytes(zipBytes, xdeltaName);
                log("[English] Selected " + xdeltaName + " from Midgard_Eng_V1.1.zip.");
            } else {
                if (string.IsNullOrEmpty(localPatchPath) || !File.Exists(localPatchPath)) {
                    throw new FileNotFoundException("Local English patch file not found: " + localPatchPath);
                }
                report(40, "Loading local English patch...");
                if (localPatchPath.EndsWith(".zip", StringComparison.OrdinalIgnoreCase)) {
                    patchBytes = ReadZipEntryBytes(File.ReadAllBytes(localPatchPath), xdeltaName);
                    log("[English] Selected " + xdeltaName + " from local archive.");
                } else if (IsArchiveFile(localPatchPath)) {
                    string tmpDir = Path.Combine(Path.GetTempPath(), "MidgardEn_" + Guid.NewGuid().ToString("N"));
                    try {
                        ExtractArchiveToDir(localPatchPath, tmpDir, log, progress);
                        string found = FindFileRecursive(tmpDir, xdeltaName);
                        if (string.IsNullOrEmpty(found)) {
                            string[] anyXd = Directory.GetFiles(tmpDir, "*.xdelta", SearchOption.AllDirectories);
                            if (anyXd.Length == 1) found = anyXd[0];
                        }
                        if (string.IsNullOrEmpty(found)) {
                            throw new FileNotFoundException("Could not find " + xdeltaName + " inside " + Path.GetFileName(localPatchPath));
                        }
                        patchBytes = File.ReadAllBytes(found);
                        log("[English] Selected " + Path.GetFileName(found) + " from local archive.");
                    } finally {
                        if (Directory.Exists(tmpDir)) {
                            try { Directory.Delete(tmpDir, true); } catch { }
                        }
                    }
                } else {
                    patchBytes = File.ReadAllBytes(localPatchPath);
                    log("[English] Loaded local patch file: " + Path.GetFileName(localPatchPath));
                }
            }

            report(84, "Applying VCDIFF (.xdelta) patch...");
            log("[English] Applying VCDIFF (.xdelta) patch...");
            byte[] enBytes = VcdiffDecoder.Apply(jpBytes, patchBytes);

            report(94, "Verifying Midgard-en.exe SHA-256...");
            string enSha = ComputeSha256Bytes(enBytes);
            if (enSha != EXE_EN_V12_SHA256) {
                throw new InvalidDataException("Patched Midgard-en.exe SHA-256 mismatch: " + enSha);
            }
            File.WriteAllBytes(Path.Combine(fullOut, "Midgard-en.exe"), enBytes);
            File.Delete(jpExePath);
            log("[English] Created verified Midgard-en.exe (SHA-256 matched).");
            report(100, "English translation applied!");
        }

        private static void UpdateDgVoodooDirectXResolution(string confPath, string resolution) {
            if (!File.Exists(confPath) || string.IsNullOrEmpty(resolution)) return;
            string[] lines = File.ReadAllLines(confPath);
            bool inDirectX = false;
            for (int i = 0; i < lines.Length; i++) {
                string trimmed = lines[i].Trim();
                if (trimmed.StartsWith("[") && trimmed.EndsWith("]")) {
                    inDirectX = string.Equals(trimmed, "[DirectX]", StringComparison.OrdinalIgnoreCase);
                    continue;
                }
                if (inDirectX && trimmed.StartsWith("Resolution", StringComparison.OrdinalIgnoreCase)) {
                    int eq = trimmed.IndexOf('=');
                    if (eq > 0 && trimmed.Substring(0, eq).Trim().Equals("Resolution", StringComparison.OrdinalIgnoreCase)) {
                        lines[i] = "Resolution                          = " + resolution;
                        break;
                    }
                }
            }
            File.WriteAllLines(confPath, lines);
        }

        public static void Step4ApplyFixesAndMod(string outDir, bool enableLocalMusic, bool installDgVoodoo, bool setXpCompat, Action<string> log, Action<int, string> progress) {
            Step4ApplyFixesAndMod(outDir, enableLocalMusic, installDgVoodoo, setXpCompat, "max_4_3", log, progress);
        }

        public static void Step4ApplyFixesAndMod(string outDir, bool enableLocalMusic, bool installDgVoodoo, bool setXpCompat, string dgVoodooResolution, Action<string> log, Action<int, string> progress) {
            Action<int, string> report = delegate(int pct, string msg) {
                if (progress != null) progress(pct, msg);
            };

            string fullOut = Path.GetFullPath(outDir);
            FolderState state = DetectFolderState(fullOut);
            string activeExe = !string.IsNullOrEmpty(state.ExePath) ? state.ExePath : Path.Combine(fullOut, "Midgard-en.exe");

            if (enableLocalMusic) {
                report(25, "Applying local-music path fix...");
                if (!File.Exists(activeExe)) {
                    throw new FileNotFoundException("Executable not found: " + activeExe);
                }
                byte[] exeBytes = File.ReadAllBytes(activeExe);
                if (BytesEqualAt(exeBytes, 0x4574A, NOCD_PATCH_30)) {
                    log("[LocalMusic] Already applied — skipping.");
                } else if (BytesEqualAt(exeBytes, 0x4574A, NOCD_ORIG_16)) {
                    Buffer.BlockCopy(NOCD_PATCH_30, 0, exeBytes, 0x4574A, NOCD_PATCH_30.Length);
                    File.WriteAllBytes(activeExe, exeBytes);
                    log("[LocalMusic] Applied 30-byte local music path redirect at 0x4574A.");
                } else {
                    throw new InvalidDataException("Unexpected bytes at 0x4574A in " + Path.GetFileName(activeExe) + "; cannot apply local-music fix.");
                }
                if (!File.Exists(Path.Combine(fullOut, "music", "BGM01.WAV"))) {
                    log("[LocalMusic] Warning: music\\BGM01.WAV was not found. Supply Midgard_JP.iso to extract music tracks.");
                }
            } else {
                log("[LocalMusic] Skipped by user (optical drive / mounted ISO required for BGM).");
            }

            if (installDgVoodoo) {
                report(55, "Installing dgVoodoo2 wrapper...");
                string dgSrc = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "dgvoodoo");
                if (!Directory.Exists(dgSrc)) {
                    throw new DirectoryNotFoundException("Bundled dgvoodoo folder not found next to MidgardPatcher.exe: " + dgSrc);
                }
                string[] dgFiles = { "DDraw.dll", "D3DImm.dll", "dgVoodoo.conf" };
                for (int i = 0; i < dgFiles.Length; i++) {
                    string srcFile = Path.Combine(dgSrc, dgFiles[i]);
                    if (File.Exists(srcFile)) {
                        File.Copy(srcFile, Path.Combine(fullOut, dgFiles[i]), true);
                    }
                }
                string outConf = Path.Combine(fullOut, "dgVoodoo.conf");
                if (!string.IsNullOrEmpty(dgVoodooResolution)) {
                    UpdateDgVoodooDirectXResolution(outConf, dgVoodooResolution);
                }
                log("[dgVoodoo2] Installed DDraw.dll, D3DImm.dll, and dgVoodoo.conf (by Dege, Resolution=" + (string.IsNullOrEmpty(dgVoodooResolution) ? "default" : dgVoodooResolution) + ").");
            } else {
                log("[dgVoodoo2] Skipped by user.");
            }

            const string layersKey = @"Software\Microsoft\Windows NT\CurrentVersion\AppCompatFlags\Layers";
            if (setXpCompat) {
                report(75, "Setting Windows XP SP3 compatibility flag...");
                using (RegistryKey key = Registry.CurrentUser.CreateSubKey(layersKey)) {
                    if (key != null) {
                        key.SetValue(activeExe, "~ WINXPSP3", RegistryValueKind.String);
                        log("[Compat] Set HKCU WINXPSP3 compatibility layer for " + activeExe);
                    }
                }
            } else {
                try {
                    using (RegistryKey key = Registry.CurrentUser.OpenSubKey(layersKey, true)) {
                        if (key != null && key.GetValue(activeExe) != null) {
                            key.DeleteValue(activeExe, false);
                            log("[Compat] Cleared stale AppCompatFlags layer (recommended with dgVoodoo2).");
                        }
                    }
                } catch { }
            }

            report(90, "Checking custom mod slot...");
            ApplyCustomMod(fullOut, log);

            report(100, "All fixes applied!");
            log("");
            log("SUCCESS! Ready to play: " + activeExe);
        }

        public static void Execute(PatchOptions opts, Action<string> log, Action<int> progress) {
            Action<int> report = delegate(int pct) {
                if (progress != null) progress(pct);
            };

            if (string.IsNullOrEmpty(opts.OutDir)) {
                throw new ArgumentException("Build folder is required.");
            }
            string outDir = Path.GetFullPath(opts.OutDir);

            report(5);
            Step1PrepareSource(opts.IsoPath, opts.ExistingDir, outDir, opts.EnableLocalMusic, log, null);
            report(35);

            if (!opts.SkipV12 && !string.IsNullOrEmpty(opts.V12UpdateDir)) {
                Step2ApplyV12(opts.V12UpdateDir, outDir, log, null);
            } else {
                log("[v1.2] Skipped (not specified or already handled).");
            }
            report(50);

            Step3ApplyEnglish(outDir, opts.EnMode, opts.EnLocalPath, log, null);
            report(75);

            Step4ApplyFixesAndMod(outDir, opts.EnableLocalMusic, opts.InstallDgVoodoo, opts.SetXpCompat, opts.DgVoodooResolution, log, null);
            report(100);
        }

        public static void ApplyCustomMod(string outDir, Action<string> log) {
            string modsDir = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "mods");
            if (Directory.Exists(modsDir) && Directory.GetFileSystemEntries(modsDir).Length > 0) {
                log("[Mod] Found files in mods\\ (reserved loader hook — add mod install logic here).");
            } else {
                log("[Mod] Reserved slot — no custom mod payload installed yet.");
            }
        }
    }
}
