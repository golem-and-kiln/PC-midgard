using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Text;
using System.Threading;
using System.Windows.Forms;

namespace MidgardPatcher {
    public class MainForm : Form {
        private Panel pnlHeader;
        private Label lblTitle;
        private Label lblSubtitle;
        private Label[] lblSteps;
        private Panel[] pages;
        private int currentPage;
        private bool isBusy;

        private readonly StringBuilder sessionLog = new StringBuilder();

        // Page 1 controls
        private TextBox txtBuildDir;
        private TextBox txtSource;
        private Panel pnlPage1Detect;
        private Label lblPage1DetectTitle;
        private Label lblPage1DetectBody;
        private ProgressBar pb1;
        private Label lblStatus1;
        private Button btnP1Action;
        private Button btnP1Skip;

        // Page 2 controls
        private Label lblPage2State;
        private TextBox txtV12Path;
        private ProgressBar pb2;
        private Label lblStatus2;
        private Button btnP2Back;
        private Button btnP2Skip;
        private Button btnP2Action;

        // Page 3 controls
        private Label lblPage3State;
        private Button btnP3Download;
        private TextBox txtEnLocal;
        private Button btnP3BrowseLocal;
        private Button btnP3ApplyLocal;
        private ProgressBar pb3;
        private Label lblStatus3;
        private Button btnP3Back;
        private Button btnP3Skip;

        // Page 4 controls
        private CheckBox chkLocalMusic;
        private CheckBox chkDgVoodoo;
        private ComboBox cboDgResolution;
        private CheckBox chkXpCompat;
        private ProgressBar pb4;
        private Label lblStatus4;
        private Button btnP4Back;
        private Button btnP4Skip;
        private Button btnP4Action;

        // Page 5 controls
        private Label lblSummary5;
        private TextBox txtLog5;
        private Button btnLaunch5;

        public MainForm() {
            Text = "Midgard Setup + Sheesh Mod Patcher";
            ClientSize = new Size(700, 520);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;
            Font = new Font("Segoe UI", 9F, FontStyle.Regular);
            BackColor = Color.White;
            AllowDrop = true;

            DragEnter += OnFormDragEnter;
            DragDrop += OnFormDragDrop;

            BuildHeader();
            BuildPages();
            AutoDetectDefaults();
            ShowPage(0);
        }

        private void BuildHeader() {
            pnlHeader = new Panel();
            pnlHeader.SetBounds(0, 0, 700, 76);
            pnlHeader.BackColor = Color.FromArgb(245, 247, 250);
            Controls.Add(pnlHeader);

            lblTitle = new Label();
            lblTitle.Text = "Midgard Setup + Sheesh Mod Patcher";
            lblTitle.UseMnemonic = false;
            lblTitle.Font = new Font("Segoe UI", 12F, FontStyle.Bold);
            lblTitle.ForeColor = Color.FromArgb(24, 34, 52);
            lblTitle.SetBounds(16, 10, 520, 24);
            pnlHeader.Controls.Add(lblTitle);

            lblSubtitle = new Label();
            lblSubtitle.UseMnemonic = false;
            lblSubtitle.Font = new Font("Segoe UI", 9F, FontStyle.Regular);
            lblSubtitle.ForeColor = Color.FromArgb(80, 92, 110);
            lblSubtitle.SetBounds(16, 34, 520, 18);
            pnlHeader.Controls.Add(lblSubtitle);

            string[] names = { "1. Build & Source", "2. v1.2 Patch", "3. English", "4. Fixes & Mod", "5. Done" };
            lblSteps = new Label[5];
            int x = 16;
            for (int i = 0; i < 5; i++) {
                Label l = new Label();
                l.UseMnemonic = false;
                l.Text = names[i];
                l.SetBounds(x, 54, 128, 18);
                l.Font = new Font("Segoe UI", 8.5F, FontStyle.Regular);
                pnlHeader.Controls.Add(l);
                lblSteps[i] = l;
                x += 132;
            }

            Panel sep = new Panel();
            sep.SetBounds(0, 75, 700, 1);
            sep.BackColor = Color.FromArgb(215, 220, 228);
            pnlHeader.Controls.Add(sep);
        }

        private void BuildPages() {
            pages = new Panel[5];
            for (int i = 0; i < 5; i++) {
                Panel p = new Panel();
                p.SetBounds(0, 76, 700, 444);
                p.BackColor = Color.White;
                p.Visible = false;
                Controls.Add(p);
                pages[i] = p;
            }

            BuildPage1(pages[0]);
            BuildPage2(pages[1]);
            BuildPage3(pages[2]);
            BuildPage4(pages[3]);
            BuildPage5(pages[4]);
        }

        private void BuildPage1(Panel p) {
            Label intro = new Label();
            intro.UseMnemonic = false;
            intro.Text = "Choose your Build Folder, then point me at your Midgard ISO, archive, or unpacked folder (drag & drop works too).";
            intro.SetBounds(20, 16, 660, 22);
            p.Controls.Add(intro);

            Label lBuild = new Label();
            lBuild.Text = "Build Folder:";
            lBuild.Font = new Font("Segoe UI", 9F, FontStyle.Bold);
            lBuild.SetBounds(20, 53, 110, 20);
            p.Controls.Add(lBuild);

            txtBuildDir = new TextBox();
            txtBuildDir.SetBounds(135, 50, 451, 23);
            txtBuildDir.TextChanged += delegate { RefreshPage1Status(); };
            p.Controls.Add(txtBuildDir);

            Button btnBrowseBuild = new Button();
            btnBrowseBuild.Text = "Browse...";
            btnBrowseBuild.SetBounds(594, 49, 86, 25);
            btnBrowseBuild.Click += delegate { BrowseFolderInto(txtBuildDir); };
            p.Controls.Add(btnBrowseBuild);

            Label lBuildHint = new Label();
            lBuildHint.Text = "Point this where you want the ISO extracted and patched (defaults to this .exe's folder).";
            lBuildHint.ForeColor = Color.SteelBlue;
            lBuildHint.SetBounds(135, 77, 545, 18);
            p.Controls.Add(lBuildHint);

            Label lSrc = new Label();
            lSrc.Text = "Game Source:";
            lSrc.Font = new Font("Segoe UI", 9F, FontStyle.Bold);
            lSrc.SetBounds(20, 119, 110, 20);
            p.Controls.Add(lSrc);

            txtSource = new TextBox();
            txtSource.SetBounds(135, 116, 360, 23);
            txtSource.TextChanged += delegate { RefreshPage1Status(); };
            p.Controls.Add(txtSource);

            Button btnBrowseSrcFile = new Button();
            btnBrowseSrcFile.Text = "Browse File...";
            btnBrowseSrcFile.SetBounds(503, 115, 88, 25);
            btnBrowseSrcFile.Click += delegate {
                using (OpenFileDialog ofd = new OpenFileDialog()) {
                    ofd.Filter = "Midgard Source (*.iso;*.zip;*.rar;*.7z)|*.iso;*.zip;*.rar;*.7z|All Files (*.*)|*.*";
                    if (ofd.ShowDialog(this) == DialogResult.OK) txtSource.Text = ofd.FileName;
                }
            };
            p.Controls.Add(btnBrowseSrcFile);

            Button btnBrowseSrcDir = new Button();
            btnBrowseSrcDir.Text = "Folder...";
            btnBrowseSrcDir.SetBounds(596, 115, 84, 25);
            btnBrowseSrcDir.Click += delegate { BrowseFolderInto(txtSource); };
            p.Controls.Add(btnBrowseSrcDir);

            Label lSrcHint = new Label();
            lSrcHint.Text = "Point me at your Midgard ISO, archive (.zip / .rar / .7z), or unpacked game folder.";
            lSrcHint.ForeColor = Color.DimGray;
            lSrcHint.SetBounds(135, 143, 545, 18);
            p.Controls.Add(lSrcHint);

            pnlPage1Detect = new Panel();
            pnlPage1Detect.SetBounds(20, 178, 660, 146);
            pnlPage1Detect.BackColor = Color.FromArgb(243, 248, 244);
            pnlPage1Detect.BorderStyle = BorderStyle.FixedSingle;
            pnlPage1Detect.Visible = false;
            p.Controls.Add(pnlPage1Detect);

            lblPage1DetectTitle = new Label();
            lblPage1DetectTitle.SetBounds(12, 10, 636, 20);
            lblPage1DetectTitle.Font = new Font("Segoe UI", 9.5F, FontStyle.Bold);
            lblPage1DetectTitle.ForeColor = Color.ForestGreen;
            pnlPage1Detect.Controls.Add(lblPage1DetectTitle);

            lblPage1DetectBody = new Label();
            lblPage1DetectBody.SetBounds(14, 34, 632, 104);
            lblPage1DetectBody.ForeColor = Color.FromArgb(40, 50, 65);
            pnlPage1Detect.Controls.Add(lblPage1DetectBody);

            pb1 = new ProgressBar();
            pb1.SetBounds(20, 340, 660, 22);
            p.Controls.Add(pb1);

            lblStatus1 = new Label();
            lblStatus1.SetBounds(20, 366, 660, 18);
            lblStatus1.ForeColor = Color.FromArgb(70, 80, 95);
            lblStatus1.Text = "Ready.";
            p.Controls.Add(lblStatus1);

            btnP1Skip = new Button();
            btnP1Skip.Text = "Skip ->";
            btnP1Skip.SetBounds(410, 396, 100, 32);
            btnP1Skip.Click += delegate { ShowPage(1); };
            p.Controls.Add(btnP1Skip);

            btnP1Action = new Button();
            btnP1Action.Text = "Extract && Continue ->";
            btnP1Action.Font = new Font("Segoe UI", 9F, FontStyle.Bold);
            btnP1Action.SetBounds(520, 396, 160, 32);
            btnP1Action.Click += OnPage1Run;
            p.Controls.Add(btnP1Action);
        }

        private void BuildPage2(Panel p) {
            Label intro = new Label();
            intro.Text = "Official Japanese v1.2 Update (Optional). If you install the English patch on the next step, it already upgrades Midgard.exe to v1.2 automatically — click Skip unless you also want the 3 extra v1.2 textures or Japanese v1.2.";
            intro.SetBounds(20, 16, 660, 42);
            p.Controls.Add(intro);

            lblPage2State = new Label();
            lblPage2State.SetBounds(20, 74, 660, 26);
            lblPage2State.Font = new Font("Segoe UI", 9.5F, FontStyle.Bold);
            lblPage2State.ForeColor = Color.FromArgb(30, 85, 145);
            lblPage2State.TextAlign = ContentAlignment.MiddleCenter;
            p.Controls.Add(lblPage2State);

            Label lHint = new Label();
            lHint.Text = "Point me at your v1.2 patch (folder, .zip, .rar, or .7z) — or click Skip.";
            lHint.ForeColor = Color.DimGray;
            lHint.TextAlign = ContentAlignment.MiddleCenter;
            lHint.SetBounds(20, 114, 660, 22);
            p.Controls.Add(lHint);

            Label lV12 = new Label();
            lV12.Text = "v1.2 Patch:";
            lV12.SetBounds(20, 154, 110, 20);
            p.Controls.Add(lV12);

            txtV12Path = new TextBox();
            txtV12Path.SetBounds(135, 151, 360, 23);
            p.Controls.Add(txtV12Path);

            Button btnFile = new Button();
            btnFile.Text = "Browse File...";
            btnFile.SetBounds(503, 150, 88, 25);
            btnFile.Click += delegate {
                using (OpenFileDialog ofd = new OpenFileDialog()) {
                    ofd.Filter = "Archive (*.zip;*.rar;*.7z)|*.zip;*.rar;*.7z|All Files (*.*)|*.*";
                    if (ofd.ShowDialog(this) == DialogResult.OK) txtV12Path.Text = ofd.FileName;
                }
            };
            p.Controls.Add(btnFile);

            Button btnDir = new Button();
            btnDir.Text = "Folder...";
            btnDir.SetBounds(596, 150, 84, 25);
            btnDir.Click += delegate { BrowseFolderInto(txtV12Path); };
            p.Controls.Add(btnDir);

            pb2 = new ProgressBar();
            pb2.SetBounds(20, 340, 660, 22);
            p.Controls.Add(pb2);

            lblStatus2 = new Label();
            lblStatus2.SetBounds(20, 366, 660, 18);
            lblStatus2.ForeColor = Color.FromArgb(70, 80, 95);
            lblStatus2.Text = "Ready (optional step).";
            p.Controls.Add(lblStatus2);

            btnP2Back = new Button();
            btnP2Back.Text = "<- Back";
            btnP2Back.SetBounds(20, 396, 95, 32);
            btnP2Back.Click += delegate { ShowPage(0); };
            p.Controls.Add(btnP2Back);

            btnP2Skip = new Button();
            btnP2Skip.Text = "Skip ->";
            btnP2Skip.SetBounds(400, 396, 100, 32);
            btnP2Skip.Click += delegate { ShowPage(2); };
            p.Controls.Add(btnP2Skip);

            btnP2Action = new Button();
            btnP2Action.Text = "Apply v1.2 && Continue ->";
            btnP2Action.Font = new Font("Segoe UI", 9F, FontStyle.Bold);
            btnP2Action.SetBounds(508, 396, 172, 32);
            btnP2Action.Click += OnPage2Run;
            p.Controls.Add(btnP2Action);
        }

        private void BuildPage3(Panel p) {
            Label intro = new Label();
            intro.UseMnemonic = false;
            intro.Text = "English Fan Translation by Yuvi & SnowyAria (Eight-Mansions/MidgardBaroque V1.1). Clicking Download & Apply Now automatically grabs the release from GitHub, picks the right JP1.0 or JP1.2 patch, and applies it to your Build Folder.";
            intro.SetBounds(20, 16, 660, 42);
            p.Controls.Add(intro);

            lblPage3State = new Label();
            lblPage3State.SetBounds(20, 68, 660, 24);
            lblPage3State.Font = new Font("Segoe UI", 9.5F, FontStyle.Bold);
            lblPage3State.ForeColor = Color.FromArgb(30, 85, 145);
            lblPage3State.TextAlign = ContentAlignment.MiddleCenter;
            p.Controls.Add(lblPage3State);

            btnP3Download = new Button();
            btnP3Download.Text = "Download && Apply Now (GitHub)";
            btnP3Download.Font = new Font("Segoe UI", 10F, FontStyle.Bold);
            btnP3Download.SetBounds(210, 104, 280, 40);
            btnP3Download.Click += OnPage3Download;
            p.Controls.Add(btnP3Download);

            LinkLabel lnkRepo = new LinkLabel();
            lnkRepo.Text = "View Eight-Mansions/MidgardBaroque on GitHub";
            lnkRepo.TextAlign = ContentAlignment.MiddleCenter;
            lnkRepo.SetBounds(180, 149, 340, 20);
            lnkRepo.LinkClicked += delegate {
                Process.Start("https://github.com/Eight-Mansions/MidgardBaroque");
            };
            p.Controls.Add(lnkRepo);

            Label lLocal = new Label();
            lLocal.Text = "Or point me at a local .zip / .rar / .7z / .xdelta file:";
            lLocal.ForeColor = Color.DimGray;
            lLocal.SetBounds(20, 190, 360, 20);
            p.Controls.Add(lLocal);

            txtEnLocal = new TextBox();
            txtEnLocal.SetBounds(20, 214, 470, 23);
            p.Controls.Add(txtEnLocal);

            btnP3BrowseLocal = new Button();
            btnP3BrowseLocal.Text = "Browse...";
            btnP3BrowseLocal.SetBounds(498, 213, 82, 25);
            btnP3BrowseLocal.Click += delegate {
                using (OpenFileDialog ofd = new OpenFileDialog()) {
                    ofd.Filter = "Translation Patch (*.zip;*.rar;*.7z;*.xdelta)|*.zip;*.rar;*.7z;*.xdelta|All Files (*.*)|*.*";
                    if (ofd.ShowDialog(this) == DialogResult.OK) txtEnLocal.Text = ofd.FileName;
                }
            };
            p.Controls.Add(btnP3BrowseLocal);

            btnP3ApplyLocal = new Button();
            btnP3ApplyLocal.Text = "Apply Local";
            btnP3ApplyLocal.SetBounds(586, 213, 94, 25);
            btnP3ApplyLocal.Click += OnPage3Local;
            p.Controls.Add(btnP3ApplyLocal);

            pb3 = new ProgressBar();
            pb3.SetBounds(20, 340, 660, 22);
            p.Controls.Add(pb3);

            lblStatus3 = new Label();
            lblStatus3.SetBounds(20, 366, 660, 18);
            lblStatus3.ForeColor = Color.FromArgb(70, 80, 95);
            lblStatus3.Text = "Ready.";
            p.Controls.Add(lblStatus3);

            btnP3Back = new Button();
            btnP3Back.Text = "<- Back";
            btnP3Back.SetBounds(20, 396, 95, 32);
            btnP3Back.Click += delegate { ShowPage(1); };
            p.Controls.Add(btnP3Back);

            btnP3Skip = new Button();
            btnP3Skip.Text = "Skip ->";
            btnP3Skip.SetBounds(580, 396, 100, 32);
            btnP3Skip.Click += delegate { ShowPage(3); };
            p.Controls.Add(btnP3Skip);
        }

        private void BuildPage4(Panel p) {
            Label intro = new Label();
            intro.Text = "Apply modern Windows compatibility fixes and mod hooks to your Build Folder.";
            intro.SetBounds(20, 16, 660, 22);
            p.Controls.Add(intro);

            chkLocalMusic = new CheckBox();
            chkLocalMusic.Text = "Enable local music path fix (play extracted music\\BGM*.WAV with no mounted ISO)";
            chkLocalMusic.Checked = true;
            chkLocalMusic.SetBounds(24, 50, 650, 24);
            p.Controls.Add(chkLocalMusic);

            chkDgVoodoo = new CheckBox();
            chkDgVoodoo.Text = "Install dgVoodoo2 DirectDraw / Direct3D wrapper (by Dege)";
            chkDgVoodoo.Checked = true;
            chkDgVoodoo.SetBounds(24, 80, 650, 24);
            chkDgVoodoo.CheckedChanged += delegate {
                if (cboDgResolution != null) cboDgResolution.Enabled = chkDgVoodoo.Checked;
            };
            p.Controls.Add(chkDgVoodoo);

            Label lblRes = new Label();
            lblRes.Text = "3D Resolution (dgVoodoo2):";
            lblRes.SetBounds(42, 113, 180, 20);
            p.Controls.Add(lblRes);

            cboDgResolution = new ComboBox();
            cboDgResolution.DropDownStyle = ComboBoxStyle.DropDownList;
            cboDgResolution.SetBounds(226, 110, 290, 24);
            cboDgResolution.Items.Add("Max 4:3 (Monitor Height - Recommended)");
            cboDgResolution.Items.Add("2x (1280x960)");
            cboDgResolution.Items.Add("3x (1920x1440)");
            cboDgResolution.Items.Add("Native (640x480 - Safest)");
            cboDgResolution.SelectedIndex = 0;
            p.Controls.Add(cboDgResolution);

            chkXpCompat = new CheckBox();
            chkXpCompat.Text = "Set Windows XP SP3 compatibility mode (leave OFF when using dgVoodoo2)";
            chkXpCompat.Checked = false;
            chkXpCompat.SetBounds(24, 144, 650, 24);
            p.Controls.Add(chkXpCompat);

            GroupBox grpMod = new GroupBox();
            grpMod.Text = "Custom Mod Payload (Reserved)";
            grpMod.SetBounds(20, 184, 660, 74);
            p.Controls.Add(grpMod);

            Label lblMod = new Label();
            lblMod.Text = "Spot saved for our upcoming Midgard mod. No custom mod payload is bundled in this release yet.";
            lblMod.ForeColor = Color.DarkSlateBlue;
            lblMod.SetBounds(14, 28, 632, 36);
            grpMod.Controls.Add(lblMod);

            pb4 = new ProgressBar();
            pb4.SetBounds(20, 340, 660, 22);
            p.Controls.Add(pb4);

            lblStatus4 = new Label();
            lblStatus4.SetBounds(20, 366, 660, 18);
            lblStatus4.ForeColor = Color.FromArgb(70, 80, 95);
            lblStatus4.Text = "Ready.";
            p.Controls.Add(lblStatus4);

            btnP4Back = new Button();
            btnP4Back.Text = "<- Back";
            btnP4Back.SetBounds(20, 396, 95, 32);
            btnP4Back.Click += delegate { ShowPage(2); };
            p.Controls.Add(btnP4Back);

            btnP4Skip = new Button();
            btnP4Skip.Text = "Skip ->";
            btnP4Skip.SetBounds(408, 396, 100, 32);
            btnP4Skip.Click += delegate { ShowPage(4); };
            p.Controls.Add(btnP4Skip);

            btnP4Action = new Button();
            btnP4Action.Text = "Apply && Finish ->";
            btnP4Action.Font = new Font("Segoe UI", 9F, FontStyle.Bold);
            btnP4Action.SetBounds(516, 396, 164, 32);
            btnP4Action.Click += OnPage4Run;
            p.Controls.Add(btnP4Action);
        }

        private void BuildPage5(Panel p) {
            Label doneTitle = new Label();
            doneTitle.Text = "Setup Complete!";
            doneTitle.Font = new Font("Segoe UI", 12F, FontStyle.Bold);
            doneTitle.ForeColor = Color.ForestGreen;
            doneTitle.SetBounds(20, 14, 300, 24);
            p.Controls.Add(doneTitle);

            lblSummary5 = new Label();
            lblSummary5.SetBounds(20, 44, 660, 34);
            p.Controls.Add(lblSummary5);

            txtLog5 = new TextBox();
            txtLog5.Multiline = true;
            txtLog5.ReadOnly = true;
            txtLog5.ScrollBars = ScrollBars.Vertical;
            txtLog5.Font = new Font("Consolas", 8.5F);
            txtLog5.BackColor = Color.FromArgb(24, 24, 28);
            txtLog5.ForeColor = Color.FromArgb(225, 225, 230);
            txtLog5.SetBounds(20, 84, 660, 294);
            p.Controls.Add(txtLog5);

            Button btnBack = new Button();
            btnBack.Text = "<- Back";
            btnBack.SetBounds(20, 396, 95, 32);
            btnBack.Click += delegate { ShowPage(3); };
            p.Controls.Add(btnBack);

            Button btnOpenFolder = new Button();
            btnOpenFolder.Text = "Open Build Folder";
            btnOpenFolder.SetBounds(300, 396, 130, 32);
            btnOpenFolder.Click += delegate {
                string bd = txtBuildDir.Text.Trim();
                if (Directory.Exists(bd)) Process.Start("explorer.exe", bd);
            };
            p.Controls.Add(btnOpenFolder);

            btnLaunch5 = new Button();
            btnLaunch5.Text = "Launch Game";
            btnLaunch5.Font = new Font("Segoe UI", 9F, FontStyle.Bold);
            btnLaunch5.SetBounds(440, 396, 130, 32);
            btnLaunch5.Click += delegate {
                FolderState st = PatchPipeline.DetectFolderState(txtBuildDir.Text.Trim());
                if (!string.IsNullOrEmpty(st.ExePath) && File.Exists(st.ExePath)) {
                    ProcessStartInfo psi = new ProcessStartInfo(st.ExePath);
                    psi.WorkingDirectory = Path.GetDirectoryName(st.ExePath);
                    Process.Start(psi);
                }
            };
            p.Controls.Add(btnLaunch5);

            Button btnClose = new Button();
            btnClose.Text = "Close";
            btnClose.SetBounds(580, 396, 100, 32);
            btnClose.Click += delegate { Close(); };
            p.Controls.Add(btnClose);
        }

        private void BrowseFolderInto(TextBox tb) {
            using (FolderBrowserDialog fbd = new FolderBrowserDialog()) {
                if (Directory.Exists(tb.Text)) fbd.SelectedPath = tb.Text;
                if (fbd.ShowDialog(this) == DialogResult.OK) tb.Text = fbd.SelectedPath;
            }
        }

        private void AutoDetectDefaults() {
            string baseDir = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\', '/');
            txtBuildDir.Text = baseDir;
            string isoNext = Path.Combine(baseDir, "Midgard_JP.iso");
            if (File.Exists(isoNext)) txtSource.Text = isoNext;
            RefreshPage1Status();
        }

        private string FormatDetectedBullets(FolderState st) {
            StringBuilder sb = new StringBuilder();
            sb.Append("\u2022 Detected: ");
            sb.Append(st.ExeName);
            sb.Append(" (");
            sb.Append(st.BaseVersion);
            if (st.HasLocalMusicPatch) sb.Append(" + LocalMusic");
            sb.AppendLine(")");

            bool anyTodo = false;
            if (st.BgmCount < 18 || !st.HasD3drm) {
                sb.AppendLine("\u2022 Step 1: Point Game Source at ISO to extract missing BGM / D3DRM.DLL");
                anyTodo = true;
            }
            if (st.BaseVersion == "JP v1.0") {
                sb.AppendLine("\u2022 Step 2: Official v1.2 update (optional)");
                anyTodo = true;
            }
            if (st.ExeName != "Midgard-en.exe" && st.BaseVersion != "EN v1.2") {
                sb.AppendLine("\u2022 Step 3: English translation");
                anyTodo = true;
            }
            if (!st.HasLocalMusicPatch || !st.HasDgVoodoo) {
                sb.Append("\u2022 Step 4: ");
                if (!st.HasLocalMusicPatch && !st.HasDgVoodoo) {
                    sb.AppendLine("Local music fix, dgVoodoo2 wrapper");
                } else if (!st.HasLocalMusicPatch) {
                    sb.AppendLine("Local music fix");
                } else {
                    sb.AppendLine("dgVoodoo2 wrapper");
                }
                anyTodo = true;
            }
            if (!anyTodo) {
                sb.AppendLine("\u2022 Everything from this wizard is already installed.");
            }
            return sb.ToString().TrimEnd();
        }

        private void RefreshPage1Status() {
            string bd = txtBuildDir.Text.Trim();
            FolderState st = PatchPipeline.DetectFolderState(bd);
            if (!string.IsNullOrEmpty(st.ExePath)) {
                lblPage1DetectTitle.Text = "Build Recognized (click Skip to continue)";
                lblPage1DetectBody.Text = FormatDetectedBullets(st);
                pnlPage1Detect.Visible = true;
                btnP1Skip.Enabled = true;
                return;
            }

            string src = txtSource.Text.Trim();
            if (!string.IsNullOrEmpty(src) && Directory.Exists(src)) {
                FolderState srcSt = PatchPipeline.DetectFolderState(src);
                if (!string.IsNullOrEmpty(srcSt.ExePath)) {
                    lblPage1DetectTitle.Text = "Source Recognized";
                    lblPage1DetectBody.Text = FormatDetectedBullets(srcSt);
                    pnlPage1Detect.Visible = true;
                    btnP1Skip.Enabled = true;
                    return;
                }
            }

            pnlPage1Detect.Visible = false;
            btnP1Skip.Enabled = false;
        }

        private void ShowPage(int index) {
            currentPage = index;
            for (int i = 0; i < 5; i++) {
                pages[i].Visible = (i == index);
                if (i < index) {
                    lblSteps[i].ForeColor = Color.ForestGreen;
                    lblSteps[i].Font = new Font("Segoe UI", 8.5F, FontStyle.Regular);
                } else if (i == index) {
                    lblSteps[i].ForeColor = Color.FromArgb(20, 90, 180);
                    lblSteps[i].Font = new Font("Segoe UI", 8.5F, FontStyle.Bold);
                } else {
                    lblSteps[i].ForeColor = Color.Gray;
                    lblSteps[i].Font = new Font("Segoe UI", 8.5F, FontStyle.Regular);
                }
            }

            string[] subtitles = {
                "Step 1 of 5 — Set Build Folder & extract game source",
                "Step 2 of 5 — Apply optional official Japanese v1.2 update",
                "Step 3 of 5 — Download & apply English translation",
                "Step 4 of 5 — Apply compatibility fixes & mod slot",
                "Step 5 of 5 — Ready to play!"
            };
            lblSubtitle.Text = subtitles[index];

            string bd = txtBuildDir.Text.Trim();
            FolderState st = PatchPipeline.DetectFolderState(bd);

            if (index == 0) {
                RefreshPage1Status();
            } else if (index == 1) {
                if (st.BaseVersion == "JP v1.2" || st.BaseVersion == "EN v1.2") {
                    lblPage2State.Text = "Detected: " + st.ExeName + " (" + st.BaseVersion + ") — already v1.2! Click Skip.";
                    lblPage2State.ForeColor = Color.ForestGreen;
                } else if (!string.IsNullOrEmpty(st.ExePath)) {
                    lblPage2State.Text = "Detected: " + st.ExeName + " (" + st.BaseVersion + ")";
                    lblPage2State.ForeColor = Color.FromArgb(30, 85, 145);
                } else {
                    lblPage2State.Text = "No Midgard executable found in Build Folder yet.";
                    lblPage2State.ForeColor = Color.DarkRed;
                }
            } else if (index == 2) {
                if (st.ExeName == "Midgard-en.exe" || st.BaseVersion == "EN v1.2") {
                    lblPage3State.Text = "Detected: Midgard-en.exe already present — click Skip to continue.";
                    lblPage3State.ForeColor = Color.ForestGreen;
                } else if (st.ExeSha256 == PatchPipeline.EXE_JP_V10_SHA256) {
                    lblPage3State.Text = "Detected: JP v1.0 Midgard.exe — will apply Midgard_JP1.0.exe.xdelta";
                    lblPage3State.ForeColor = Color.FromArgb(30, 85, 145);
                } else if (st.ExeSha256 == PatchPipeline.EXE_JP_V12_SHA256) {
                    lblPage3State.Text = "Detected: JP v1.2 Midgard.exe — will apply Midgard_JP1.2.exe.xdelta";
                    lblPage3State.ForeColor = Color.FromArgb(30, 85, 145);
                } else {
                    string desc = st.Describe();
                    lblPage3State.Text = string.IsNullOrEmpty(desc) ? "No Midgard executable found in Build Folder." : ("Detected: " + desc);
                    lblPage3State.ForeColor = Color.DarkGoldenrod;
                }
            } else if (index == 4) {
                lblSummary5.Text = "Build Folder: " + bd + Environment.NewLine + st.Describe();
                txtLog5.Text = sessionLog.ToString();
                txtLog5.SelectionStart = txtLog5.TextLength;
                txtLog5.ScrollToCaret();
                btnLaunch5.Enabled = (!string.IsNullOrEmpty(st.ExePath) && File.Exists(st.ExePath));
            }
        }

        private void LogMsg(string msg) {
            sessionLog.AppendLine(msg);
        }

        private void RunAsyncStep(ProgressBar pb, Label statusLbl, Action work, int nextPageIndex) {
            if (isBusy) return;
            isBusy = true;
            SetCurrentPageControlsEnabled(false);
            pb.Value = 0;
            statusLbl.Text = "Working...";

            Thread t = new Thread(delegate() {
                try {
                    work();
                    BeginInvoke(new Action(delegate() {
                        pb.Value = 100;
                        isBusy = false;
                        SetCurrentPageControlsEnabled(true);
                        ShowPage(nextPageIndex);
                    }));
                } catch (Exception ex) {
                    LogMsg("ERROR: " + ex.Message);
                    BeginInvoke(new Action(delegate() {
                        isBusy = false;
                        SetCurrentPageControlsEnabled(true);
                        statusLbl.Text = "Error: " + ex.Message;
                        MessageBox.Show(this, ex.Message, "Midgard Setup Error", MessageBoxButtons.OK, MessageBoxIcon.Error);
                    }));
                }
            });
            t.IsBackground = true;
            t.Start();
        }

        private void SetCurrentPageControlsEnabled(bool enabled) {
            foreach (Control c in pages[currentPage].Controls) {
                if (c is ProgressBar || c is Label || c is Panel) continue;
                c.Enabled = enabled;
            }
            if (enabled && currentPage == 0) {
                RefreshPage1Status();
            } else if (enabled && currentPage == 3 && cboDgResolution != null) {
                cboDgResolution.Enabled = chkDgVoodoo.Checked;
            }
        }

        private Action<int, string> MakeProgressUpdater(ProgressBar pb, Label lbl) {
            return delegate(int pct, string text) {
                if (InvokeRequired) {
                    BeginInvoke(new Action<int, string>(delegate(int p, string t) {
                        pb.Value = Math.Max(0, Math.Min(100, p));
                        if (!string.IsNullOrEmpty(t)) lbl.Text = t;
                    }), pct, text);
                } else {
                    pb.Value = Math.Max(0, Math.Min(100, pct));
                    if (!string.IsNullOrEmpty(text)) lbl.Text = text;
                }
            };
        }

        private void OnPage1Run(object sender, EventArgs e) {
            string src = txtSource.Text.Trim();
            string build = txtBuildDir.Text.Trim();
            Action<int, string> prog = MakeProgressUpdater(pb1, lblStatus1);

            RunAsyncStep(pb1, lblStatus1, delegate() {
                PatchPipeline.Step1PrepareSource(src, null, build, true, LogMsg, prog);
            }, 1);
        }

        private void OnPage2Run(object sender, EventArgs e) {
            string v12 = txtV12Path.Text.Trim();
            string build = txtBuildDir.Text.Trim();
            Action<int, string> prog = MakeProgressUpdater(pb2, lblStatus2);

            RunAsyncStep(pb2, lblStatus2, delegate() {
                PatchPipeline.Step2ApplyV12(v12, build, LogMsg, prog);
            }, 2);
        }

        private void OnPage3Download(object sender, EventArgs e) {
            string build = txtBuildDir.Text.Trim();
            Action<int, string> prog = MakeProgressUpdater(pb3, lblStatus3);

            RunAsyncStep(pb3, lblStatus3, delegate() {
                PatchPipeline.Step3ApplyEnglish(build, EnglishPatchMode.DownloadGitHub, null, LogMsg, prog);
            }, 3);
        }

        private void OnPage3Local(object sender, EventArgs e) {
            string build = txtBuildDir.Text.Trim();
            string local = txtEnLocal.Text.Trim();
            Action<int, string> prog = MakeProgressUpdater(pb3, lblStatus3);

            RunAsyncStep(pb3, lblStatus3, delegate() {
                PatchPipeline.Step3ApplyEnglish(build, EnglishPatchMode.LocalFile, local, LogMsg, prog);
            }, 3);
        }

        private void OnPage4Run(object sender, EventArgs e) {
            string build = txtBuildDir.Text.Trim();
            bool lm = chkLocalMusic.Checked;
            bool dg = chkDgVoodoo.Checked;
            bool xp = chkXpCompat.Checked;
            string[] resValues = { "max_4_3", "1280x960", "1920x1440", "unforced" };
            int idx = (cboDgResolution != null && cboDgResolution.SelectedIndex >= 0 && cboDgResolution.SelectedIndex < resValues.Length)
                ? cboDgResolution.SelectedIndex : 0;
            string res = resValues[idx];
            Action<int, string> prog = MakeProgressUpdater(pb4, lblStatus4);

            RunAsyncStep(pb4, lblStatus4, delegate() {
                PatchPipeline.Step4ApplyFixesAndMod(build, lm, dg, xp, res, LogMsg, prog);
            }, 4);
        }

        private void OnFormDragEnter(object sender, DragEventArgs e) {
            if (e.Data.GetDataPresent(DataFormats.FileDrop)) e.Effect = DragDropEffects.Copy;
        }

        private void OnFormDragDrop(object sender, DragEventArgs e) {
            string[] paths = (string[])e.Data.GetData(DataFormats.FileDrop);
            if (paths == null || paths.Length == 0) return;
            for (int i = 0; i < paths.Length; i++) {
                string p = paths[i];
                if (p.EndsWith(".iso", StringComparison.OrdinalIgnoreCase)) {
                    txtSource.Text = p;
                } else if (p.EndsWith(".xdelta", StringComparison.OrdinalIgnoreCase)) {
                    txtEnLocal.Text = p;
                } else if (Directory.Exists(p) || PatchPipeline.IsArchiveFile(p)) {
                    if (currentPage == 1) txtV12Path.Text = p;
                    else if (currentPage == 2) txtEnLocal.Text = p;
                    else txtSource.Text = p;
                }
            }
        }
    }
}
