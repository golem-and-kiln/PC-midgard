using System;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace MidgardPatcher {
    public static class Program {
        [DllImport("kernel32.dll")]
        private static extern bool AttachConsole(int dwProcessId);

        private static bool HasFlag(string[] args, string flag) {
            for (int i = 0; i < args.Length; i++) {
                if (string.Equals(args[i], flag, StringComparison.OrdinalIgnoreCase)) return true;
            }
            return false;
        }

        private static string GetArg(string[] args, string key) {
            for (int i = 0; i < args.Length - 1; i++) {
                if (string.Equals(args[i], key, StringComparison.OrdinalIgnoreCase)) return args[i + 1];
            }
            return null;
        }

        [STAThread]
        public static int Main(string[] args) {
            if (HasFlag(args, "--cli")) {
                if (!Console.IsOutputRedirected) {
                    AttachConsole(-1);
                }
                try {
                    PatchOptions opts = new PatchOptions();
                    opts.IsoPath = GetArg(args, "--iso");
                    opts.ExistingDir = GetArg(args, "--existing");
                    opts.OutDir = GetArg(args, "--build") ?? GetArg(args, "--out");
                    if (string.IsNullOrEmpty(opts.OutDir)) {
                        opts.OutDir = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\', '/');
                    }
                    opts.V12UpdateDir = GetArg(args, "--v12-dir");
                    opts.SkipV12 = string.IsNullOrEmpty(opts.V12UpdateDir);

                    if (HasFlag(args, "--skip-en")) {
                        opts.EnMode = EnglishPatchMode.Skip;
                    } else if (!string.IsNullOrEmpty(GetArg(args, "--en-file"))) {
                        opts.EnMode = EnglishPatchMode.LocalFile;
                        opts.EnLocalPath = GetArg(args, "--en-file");
                    } else {
                        opts.EnMode = EnglishPatchMode.DownloadGitHub;
                    }

                    opts.EnableLocalMusic = !HasFlag(args, "--skip-local-music");
                    opts.InstallDgVoodoo = !HasFlag(args, "--skip-dgvoodoo");
                    opts.SetXpCompat = HasFlag(args, "--set-xp-compat");
                    string resArg = GetArg(args, "--resolution");
                    if (!string.IsNullOrEmpty(resArg)) {
                        opts.DgVoodooResolution = resArg;
                    }

                    PatchPipeline.Execute(opts, delegate(string msg) {
                        Console.WriteLine(msg);
                    }, null);
                    return 0;
                } catch (Exception ex) {
                    Console.Error.WriteLine("ERROR: " + ex.Message);
                    return 1;
                }
            }

            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
            return 0;
        }
    }
}
