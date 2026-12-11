using System;
using System.Collections.Generic;
using System.IO;
using System.Text;

namespace MidgardPatcher {
    /// <summary>
    /// Standalone ISO9660 reader and InstallShield 3 (_SETUP.1) PKWARE DCL Implode decompressor.
    /// </summary>
    public static class IsoAndIS3 {
        private static readonly byte[] LEN_REP = { 2, 35, 36, 53, 38, 23 };
        private static readonly byte[] DIST_REP = { 2, 20, 53, 230, 247, 151, 248 };
        private static readonly byte[] LIT_REP = {
            11, 124, 8, 7, 28, 7, 188, 13, 76, 4, 10, 8, 12, 10, 12, 10, 8, 23, 8,
            9, 7, 6, 7, 8, 7, 6, 55, 8, 23, 24, 12, 11, 7, 9, 11, 12, 6, 7, 22, 5,
            7, 24, 6, 11, 9, 6, 7, 22, 7, 11, 38, 7, 9, 8, 25, 11, 8, 11, 9, 12,
            8, 12, 5, 38, 5, 38, 5, 11, 7, 5, 6, 21, 6, 10, 53, 8, 7, 24, 10, 27,
            44, 253, 253, 253, 252, 252, 252, 13, 12, 45, 12, 45, 12, 61, 12, 45, 44, 173
        };
        private static readonly int[] LEN_BASE = { 3, 2, 4, 5, 6, 7, 8, 9, 10, 12, 16, 24, 40, 72, 136, 264 };
        private static readonly int[] LEN_EXTRA = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 6, 7, 8 };

        private struct HuffTable {
            public int[] Count;
            public int[] Symbols;
            public int MaxLen;
        }

        private static HuffTable BuildHuff(byte[] rep) {
            List<int> lengths = new List<int>();
            for (int i = 0; i < rep.Length; i++) {
                byte b = rep[i];
                int cnt = (b >> 4) + 1;
                int len = b & 0x0f;
                for (int j = 0; j < cnt; j++) lengths.Add(len);
            }
            int maxLen = 0;
            for (int i = 0; i < lengths.Count; i++) {
                if (lengths[i] > maxLen) maxLen = lengths[i];
            }
            int[] count = new int[maxLen + 1];
            for (int i = 0; i < lengths.Count; i++) count[lengths[i]]++;
            int[] offs = new int[maxLen + 1];
            for (int l = 1; l < maxLen; l++) offs[l + 1] = offs[l] + count[l];
            int[] sym = new int[lengths.Count];
            for (int s = 0; s < lengths.Count; s++) {
                int l = lengths[s];
                if (l != 0) sym[offs[l]++] = s;
            }
            HuffTable h = new HuffTable();
            h.Count = count;
            h.Symbols = sym;
            h.MaxLen = maxLen;
            return h;
        }

        private static readonly HuffTable LEN_HUFF = BuildHuff(LEN_REP);
        private static readonly HuffTable DIST_HUFF = BuildHuff(DIST_REP);
        private static readonly HuffTable LIT_HUFF = BuildHuff(LIT_REP);

        private static byte[] Blast(byte[] src, int expectedLen) {
            if (src.Length < 3) throw new InvalidDataException("PKWARE DCL stream too short.");
            int lit = src[0];
            int dictBits = src[1];
            if ((lit != 0 && lit != 1) || (dictBits != 4 && dictBits != 5 && dictBits != 6)) {
                throw new InvalidDataException("Invalid PKWARE DCL stream header.");
            }
            byte[] dst = new byte[expectedLen];
            int outPos = 0;
            int pos = 2;
            uint bitbuf = 0;
            int bitcnt = 0;

            Func<int, int> bits = delegate(int n) {
                while (bitcnt < n) {
                    bitbuf |= (uint)src[pos++] << bitcnt;
                    bitcnt += 8;
                }
                int v = (int)(bitbuf & ((1u << n) - 1u));
                bitbuf >>= n;
                bitcnt -= n;
                return v;
            };

            Func<HuffTable, int> decode = delegate(HuffTable h) {
                int code = 0;
                int first = 0;
                int index = 0;
                for (int l = 1; l <= h.MaxLen; l++) {
                    if (bitcnt == 0) {
                        bitbuf = src[pos++];
                        bitcnt = 8;
                    }
                    code |= ((int)(bitbuf & 1u) ^ 1);
                    bitbuf >>= 1;
                    bitcnt--;
                    int c = h.Count[l];
                    if (code - c < first) return h.Symbols[index + (code - first)];
                    index += c;
                    first = (first + c) << 1;
                    code <<= 1;
                }
                throw new InvalidDataException("Invalid Huffman code in PKWARE DCL stream.");
            };

            while (true) {
                if (bits(1) != 0) {
                    int sym = decode(LEN_HUFF);
                    int length = LEN_BASE[sym] + bits(LEN_EXTRA[sym]);
                    if (length == 519) break;
                    int extra = (length == 2) ? 2 : dictBits;
                    int dist = (decode(DIST_HUFF) << extra) + bits(extra) + 1;
                    for (int i = 0; i < length; i++) {
                        dst[outPos] = dst[outPos - dist];
                        outPos++;
                    }
                } else {
                    dst[outPos++] = (byte)(lit != 0 ? decode(LIT_HUFF) : bits(8));
                }
            }
            if (outPos != expectedLen) {
                throw new InvalidDataException(string.Format("Decompressed length mismatch: {0} != {1}", outPos, expectedLen));
            }
            return dst;
        }

        private class IsoEntry {
            public string Name;
            public bool IsDir;
            public uint Lba;
            public uint Size;
        }

        private static List<IsoEntry> ReadIsoDir(FileStream fs, uint lba, uint size) {
            fs.Position = (long)lba * 2048L;
            byte[] data = new byte[size];
            int read = 0;
            while (read < data.Length) {
                int r = fs.Read(data, read, data.Length - read);
                if (r <= 0) break;
                read += r;
            }
            List<IsoEntry> entries = new List<IsoEntry>();
            Encoding sjis = Encoding.GetEncoding("shift_jis");
            int pos = 0;
            while (pos < data.Length) {
                int recLen = data[pos];
                if (recLen == 0) {
                    int nextSec = ((pos / 2048) + 1) * 2048;
                    if (nextSec >= data.Length) break;
                    pos = nextSec;
                    continue;
                }
                int nameLen = data[pos + 32];
                if (nameLen == 1 && (data[pos + 33] == 0 || data[pos + 33] == 1)) {
                    pos += recLen;
                    continue;
                }
                string rawName = sjis.GetString(data, pos + 33, nameLen);
                int semi = rawName.IndexOf(';');
                if (semi >= 0) rawName = rawName.Substring(0, semi);

                IsoEntry e = new IsoEntry();
                e.Name = rawName;
                e.IsDir = (data[pos + 25] & 2) != 0;
                e.Lba = BitConverter.ToUInt32(data, pos + 2);
                e.Size = BitConverter.ToUInt32(data, pos + 10);
                entries.Add(e);
                pos += recLen;
            }
            return entries;
        }

        private static IsoEntry FindEntry(List<IsoEntry> list, string name) {
            for (int i = 0; i < list.Count; i++) {
                if (string.Equals(list[i].Name, name, StringComparison.OrdinalIgnoreCase)) {
                    return list[i];
                }
            }
            throw new FileNotFoundException("ISO entry not found: " + name);
        }

        private static void CopyIsoFile(FileStream fs, IsoEntry entry, string destPath) {
            Directory.CreateDirectory(Path.GetDirectoryName(destPath));
            fs.Position = (long)entry.Lba * 2048L;
            byte[] buf = new byte[65536];
            long remaining = entry.Size;
            using (FileStream outFs = File.Create(destPath)) {
                while (remaining > 0) {
                    int toRead = (int)Math.Min(buf.Length, remaining);
                    int r = fs.Read(buf, 0, toRead);
                    if (r <= 0) throw new EndOfStreamException("Unexpected EOF reading ISO entry " + entry.Name);
                    outFs.Write(buf, 0, r);
                    remaining -= r;
                }
            }
        }

        public static void EnsureGameDirs(string outDir) {
            Directory.CreateDirectory(outDir);
            for (int i = 0; i <= 12; i++) {
                Directory.CreateDirectory(Path.Combine(outDir, i.ToString("00")));
            }
            string playerDat = Path.Combine(outDir, "player.dat");
            if (!File.Exists(playerDat)) {
                File.WriteAllBytes(playerDat, new byte[0]);
            }
        }

        public static void ExtractFromIso(string isoPath, string outDir, bool extractGameAssets, bool extractD3drm, bool extractMusic, Action<string> log) {
            ExtractFromIso(isoPath, outDir, extractGameAssets, extractD3drm, extractMusic, log, null);
        }

        public static void ExtractFromIso(string isoPath, string outDir, bool extractGameAssets, bool extractD3drm, bool extractMusic, Action<string> log, Action<int, string> progress) {
            Action<int, string> report = delegate(int pct, string status) {
                if (progress != null) progress(pct, status);
            };
            Directory.CreateDirectory(outDir);
            using (FileStream fs = File.OpenRead(isoPath))
            using (BinaryReader br = new BinaryReader(fs)) {
                report(2, "Reading ISO9660 filesystem...");
                fs.Position = 16L * 2048L;
                byte[] pvd = br.ReadBytes(2048);
                if (pvd.Length < 2048 || pvd[0] != 1 || Encoding.ASCII.GetString(pvd, 1, 5) != "CD001") {
                    throw new InvalidDataException("Not a valid ISO9660 Primary Volume Descriptor.");
                }
                uint rootLba = BitConverter.ToUInt32(pvd, 158);
                uint rootSize = BitConverter.ToUInt32(pvd, 166);
                List<IsoEntry> root = ReadIsoDir(fs, rootLba, rootSize);

                if (extractD3drm) {
                    report(5, "Extracting DIRECTX\\D3DRM.DLL...");
                    IsoEntry directxDir = FindEntry(root, "DIRECTX");
                    List<IsoEntry> dxEntries = ReadIsoDir(fs, directxDir.Lba, directxDir.Size);
                    IsoEntry d3drm = FindEntry(dxEntries, "D3DRM.DLL");
                    CopyIsoFile(fs, d3drm, Path.Combine(outDir, "D3DRM.DLL"));
                    log("[ISO] Extracted DIRECTX\\D3DRM.DLL");
                }

                if (extractMusic) {
                    IsoEntry musicDir = FindEntry(root, "MUSIC");
                    List<IsoEntry> musicEntries = ReadIsoDir(fs, musicDir.Lba, musicDir.Size);
                    List<IsoEntry> wavs = new List<IsoEntry>();
                    for (int i = 0; i < musicEntries.Count; i++) {
                        IsoEntry me = musicEntries[i];
                        if (!me.IsDir && me.Name.EndsWith(".WAV", StringComparison.OrdinalIgnoreCase)) {
                            wavs.Add(me);
                        }
                    }
                    if (wavs.Count == 0) {
                        throw new InvalidDataException("No BGM*.WAV files found in ISO MUSIC directory.");
                    }
                    string outMusicDir = Path.Combine(outDir, "music");
                    Directory.CreateDirectory(outMusicDir);
                    for (int i = 0; i < wavs.Count; i++) {
                        int pct = extractGameAssets ? (8 + (i * 22) / wavs.Count) : (10 + (i * 88) / wavs.Count);
                        report(pct, string.Format("Extracting music ({0}/{1}): {2}", i + 1, wavs.Count, wavs[i].Name));
                        CopyIsoFile(fs, wavs[i], Path.Combine(outMusicDir, wavs[i].Name));
                    }
                    log(string.Format("[ISO] Extracted {0} music tracks to music\\", wavs.Count));
                }

                if (extractGameAssets) {
                    report(30, "Reading _SETUP.1 archive...");
                    IsoEntry setup1 = FindEntry(root, "_SETUP.1");
                    long baseOff = (long)setup1.Lba * 2048L;
                    fs.Position = baseOff;
                    byte[] hdr = br.ReadBytes(64);
                    uint magic = BitConverter.ToUInt32(hdr, 0);
                    if (magic != 0x8c655d13u) {
                        throw new InvalidDataException("Invalid _SETUP.1 InstallShield 3 signature.");
                    }
                    int fileCount = BitConverter.ToUInt16(hdr, 12);
                    uint tocOff = BitConverter.ToUInt32(hdr, 41);
                    uint tocSz = BitConverter.ToUInt32(hdr, 45);
                    int dirCount = BitConverter.ToUInt16(hdr, 49);
                    uint flOff = BitConverter.ToUInt32(hdr, 51);
                    uint flSz = BitConverter.ToUInt32(hdr, 55);

                    fs.Position = baseOff + tocOff;
                    byte[] dtoc = br.ReadBytes((int)tocSz);
                    List<string> dirs = new List<string>();
                    int p = 0;
                    for (int i = 0; i < dirCount; i++) {
                        int csz = BitConverter.ToUInt16(dtoc, p + 2);
                        int nl = BitConverter.ToUInt16(dtoc, p + 4);
                        dirs.Add(Encoding.ASCII.GetString(dtoc, p + 6, nl));
                        p += csz;
                    }

                    Dictionary<string, string> groupMap = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
                    groupMap["Group1"] = "";
                    groupMap["Group15"] = "Movie";
                    groupMap["Group16"] = "Bitmap";
                    groupMap["Group17"] = "Texture";
                    groupMap["Group18"] = "Wave";

                    fs.Position = baseOff + flOff;
                    byte[] ftoc = br.ReadBytes((int)flSz);
                    p = 0;
                    int extracted = 0;
                    for (int i = 0; i < fileCount; i++) {
                        int di = BitConverter.ToUInt16(ftoc, p + 1);
                        int us = BitConverter.ToInt32(ftoc, p + 3);
                        int cs = BitConverter.ToInt32(ftoc, p + 7);
                        uint doff = BitConverter.ToUInt32(ftoc, p + 11);
                        int csz = BitConverter.ToUInt16(ftoc, p + 23);
                        int nl = ftoc[p + 29];
                        string fn = Encoding.ASCII.GetString(ftoc, p + 30, nl);
                        p += csz;

                        string grp = dirs[di];
                        string sub;
                        if (!groupMap.TryGetValue(grp, out sub)) {
                            throw new InvalidDataException("Unexpected InstallShield group: " + grp);
                        }
                        if (grp.Equals("Group1", StringComparison.OrdinalIgnoreCase)) {
                            if (!fn.Equals("game00.dat", StringComparison.OrdinalIgnoreCase) &&
                                !fn.Equals("Midgard.exe", StringComparison.OrdinalIgnoreCase)) {
                                continue;
                            }
                        }

                        if (i % 10 == 0 || i == fileCount - 1 || us > 500000) {
                            int pct = 32 + ((i + 1) * 66) / fileCount;
                            report(pct, string.Format("Decompressing ({0}/{1}): {2}", i + 1, fileCount, fn));
                        }

                        fs.Position = baseOff + doff;
                        byte[] comp = br.ReadBytes(cs);
                        byte[] raw = Blast(comp, us);

                        string targetDir = string.IsNullOrEmpty(sub) ? outDir : Path.Combine(outDir, sub);
                        Directory.CreateDirectory(targetDir);
                        File.WriteAllBytes(Path.Combine(targetDir, fn), raw);
                        extracted++;
                    }
                    EnsureGameDirs(outDir);
                    log(string.Format("[ISO] Decompressed {0} core files from _SETUP.1", extracted));
                }
                report(100, "ISO extraction complete!");
            }
        }
    }
}
