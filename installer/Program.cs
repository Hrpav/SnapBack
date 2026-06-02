using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Threading.Tasks;
using System.Windows.Forms;

// snapback installer as a C# file

namespace SnapBackInstaller;

internal static class Program
{
    [STAThread]
    private static void Main()
    {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Application.Run(new InstallerForm());
    }
}

internal sealed class InstallerForm : Form
{
    private readonly Font _uiFont = new("Microsoft Sans Serif", 8.25f);
    private readonly Panel _content = new();
    private readonly Button _backButton = new();
    private readonly Button _nextButton = new();
    private readonly Button _cancelButton = new();
    private readonly List<Panel> _pages = new();

    private TextBox _pathBox = null!;
    private CheckBox _desktopShortcutBox = null!;
    private CheckBox _startMenuShortcutBox = null!;
    private TextBox _detailsBox = null!;
    private ProgressBar _progressBar = null!;
    private Label _progressLabel = null!;

    private int _pageIndex;
    private bool _installStarted;
    private bool _installComplete;

    public InstallerForm()
    {
        Text = "SnapBack Setup";
        Font = _uiFont;
        FormBorderStyle = FormBorderStyle.FixedDialog;
        MaximizeBox = false;
        MinimizeBox = false;
        StartPosition = FormStartPosition.CenterScreen;
        ClientSize = new Size(620, 420);

        BuildLayout();
        BuildPages();
        ShowPage(0);
    }

    private string InstallPath => string.IsNullOrWhiteSpace(_pathBox.Text)
        ? @"C:\Program Files\SnapBack"
        : _pathBox.Text.Trim();

    private void BuildLayout()
    {
        _content.SetBounds(0, 0, ClientSize.Width, 360);
        _content.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right | AnchorStyles.Bottom;
        Controls.Add(_content);

        Label separator = new()
        {
            BorderStyle = BorderStyle.Fixed3D,
            Left = 0,
            Top = 360,
            Width = ClientSize.Width,
            Height = 2,
            Anchor = AnchorStyles.Left | AnchorStyles.Right | AnchorStyles.Bottom
        };
        Controls.Add(separator);

        _backButton.Text = "Back";
        _backButton.SetBounds(330, 378, 75, 24);
        _backButton.Anchor = AnchorStyles.Right | AnchorStyles.Bottom;
        _backButton.Click += (_, _) => ShowPage(_pageIndex - 1);
        Controls.Add(_backButton);

        _nextButton.Text = "Next";
        _nextButton.SetBounds(410, 378, 75, 24);
        _nextButton.Anchor = AnchorStyles.Right | AnchorStyles.Bottom;
        _nextButton.Click += async (_, _) => await NextAsync();
        Controls.Add(_nextButton);

        _cancelButton.Text = "Cancel";
        _cancelButton.SetBounds(500, 378, 75, 24);
        _cancelButton.Anchor = AnchorStyles.Right | AnchorStyles.Bottom;
        _cancelButton.Click += (_, _) => Close();
        Controls.Add(_cancelButton);
    }

    private void BuildPages()
    {
        _pages.Add(CreateWelcomePage());
        _pages.Add(CreateLicensePage());
        _pages.Add(CreatePathPage());
        _pages.Add(CreateShortcutPage());
        _pages.Add(CreateInstallPage());
        _pages.Add(CreateDonePage());
    }

    private Panel BasePage(string title, string subtitle)
    {
        Panel page = new() { Dock = DockStyle.Fill };

        Label titleLabel = new()
        {
            Text = title,
            Font = new Font(_uiFont.FontFamily, 14f, FontStyle.Bold),
            Left = 24,
            Top = 22,
            Width = 560,
            Height = 28
        };
        page.Controls.Add(titleLabel);

        Label subtitleLabel = new()
        {
            Text = subtitle,
            Left = 24,
            Top = 58,
            Width = 560,
            Height = 36
        };
        page.Controls.Add(subtitleLabel);

        return page;
    }

    private Panel CreateWelcomePage()
    {
        Panel page = BasePage(
            "Welcome to SnapBack Setup",
            "This installer will install SnapBack on your computer.");

        Label body = new()
        {
            Text = "SnapBack is a small Windows background utility that lets you hold Ctrl and double-click a normal application window to switch it between maximized and floating states.",
            Left = 24,
            Top = 122,
            Width = 548,
            Height = 70
        };
        page.Controls.Add(body);

        Label note = new()
        {
            Text = "Click Next to continue.",
            Left = 24,
            Top = 214,
            Width = 548,
            Height = 22
        };
        page.Controls.Add(note);

        return page;
    }

    private Panel CreateLicensePage()
    {
        Panel page = BasePage(
            "License Agreement",
            "Review the license terms before installing SnapBack.");

        TextBox licenseBox = new()
        {
            Left = 24,
            Top = 104,
            Width = 548,
            Height = 246,
            Multiline = true,
            ReadOnly = true,
            ScrollBars = ScrollBars.Vertical,
            Text = ReadEmbeddedText("Payload.License.txt")
        };
        page.Controls.Add(licenseBox);

        return page;
    }

    private Panel CreatePathPage()
    {
        Panel page = BasePage(
            "Choose Install Location",
            "Select the folder where SnapBack should be installed.");

        Label pathLabel = new()
        {
            Text = "Install SnapBack to:",
            Left = 24,
            Top = 124,
            Width = 548,
            Height = 20
        };
        page.Controls.Add(pathLabel);

        _pathBox = new TextBox
        {
            Left = 24,
            Top = 150,
            Width = 440,
            Height = 22,
            Text = @"C:\Program Files\SnapBack"
        };
        page.Controls.Add(_pathBox);

        Button browseButton = new()
        {
            Text = "Browse...",
            Left = 476,
            Top = 148,
            Width = 96,
            Height = 24
        };
        browseButton.Click += (_, _) => BrowseForFolder();
        page.Controls.Add(browseButton);

        return page;
    }

    private Panel CreateShortcutPage()
    {
        Panel page = BasePage(
            "Select Additional Tasks",
            "Choose which shortcuts should be created.");

        _desktopShortcutBox = new CheckBox
        {
            Text = "Create a desktop shortcut",
            Left = 34,
            Top = 130,
            Width = 300,
            Height = 24,
            Checked = false
        };
        page.Controls.Add(_desktopShortcutBox);

        _startMenuShortcutBox = new CheckBox
        {
            Text = "Create a Start Menu shortcut",
            Left = 34,
            Top = 160,
            Width = 300,
            Height = 24,
            Checked = true
        };
        page.Controls.Add(_startMenuShortcutBox);

        return page;
    }

    private Panel CreateInstallPage()
    {
        Panel page = BasePage(
            "Installing SnapBack",
            "Setup is installing SnapBack on your computer.");

        _detailsBox = new TextBox
        {
            Left = 24,
            Top = 108,
            Width = 548,
            Height = 184,
            Multiline = true,
            ReadOnly = true,
            ScrollBars = ScrollBars.Vertical
        };
        page.Controls.Add(_detailsBox);

        _progressBar = new ProgressBar
        {
            Left = 24,
            Top = 310,
            Width = 548,
            Height = 20,
            Minimum = 0,
            Maximum = 100
        };
        page.Controls.Add(_progressBar);

        _progressLabel = new Label
        {
            Text = "0%",
            Left = 24,
            Top = 334,
            Width = 548,
            Height = 18
        };
        page.Controls.Add(_progressLabel);

        return page;
    }

    private Panel CreateDonePage()
    {
        Panel page = BasePage(
            "SnapBack is ready to go!",
            "Setup has finished installing SnapBack.");

        Label body = new()
        {
            Text = "SnapBack has been installed. Start it from the Start Menu shortcut, desktop shortcut, or directly from the installation folder.",
            Left = 24,
            Top = 126,
            Width = 548,
            Height = 60
        };
        page.Controls.Add(body);

        return page;
    }

    private void BrowseForFolder()
    {
        using FolderBrowserDialog dialog = new()
        {
            Description = "Select the SnapBack install folder",
            SelectedPath = InstallPath,
            ShowNewFolderButton = true
        };

        if (dialog.ShowDialog(this) == DialogResult.OK)
        {
            _pathBox.Text = dialog.SelectedPath;
        }
    }

    private async Task NextAsync()
    {
        if (_installComplete && _pageIndex == _pages.Count - 1)
        {
            Close();
            return;
        }

        if (_pageIndex == 3)
        {
            ShowPage(4);
            await StartInstallAsync();
            return;
        }

        if (_pageIndex < _pages.Count - 1)
        {
            ShowPage(_pageIndex + 1);
        }
    }

    private void ShowPage(int index)
    {
        if (index < 0 || index >= _pages.Count || (_installStarted && !_installComplete))
        {
            return;
        }

        _pageIndex = index;
        _content.Controls.Clear();
        _content.Controls.Add(_pages[index]);

        _backButton.Enabled = index > 0 && index < 4;
        _cancelButton.Enabled = !_installComplete;
        _nextButton.Enabled = true;
        _nextButton.Text = index == _pages.Count - 1 ? "Finish" : "Next";
    }

    private async Task StartInstallAsync()
    {
        if (_installStarted)
        {
            return;
        }

        _installStarted = true;
        _backButton.Enabled = false;
        _nextButton.Enabled = false;
        _cancelButton.Enabled = false;

        try
        {
            await Task.Run(InstallFiles);
            _installComplete = true;
            SetProgress(100, "Installation complete.");
            await Task.Delay(350);
            ShowPage(5);
        }
        catch (Exception ex)
        {
            _installStarted = false;
            _cancelButton.Enabled = true;
            _nextButton.Enabled = true;
            AddDetail("Installation failed: " + ex.Message);
            MessageBox.Show(this, ex.Message, "SnapBack Setup", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void InstallFiles()
    {
        string installPath = InstallPath;
        SetProgress(5, "Creating installation folder...");
        Directory.CreateDirectory(installPath);

        WritePayload("Payload.SnapBack.exe", Path.Combine(installPath, "SnapBack.exe"), 30);
        WritePayload("Payload.SnapBack.cfg", Path.Combine(installPath, "SnapBack.cfg"), 50);
        WritePayload("Payload.SnapBack.ico", Path.Combine(installPath, "SnapBack.ico"), 65);
        WritePayload("Payload.License.txt", Path.Combine(installPath, "License.txt"), 75);

        if (_startMenuShortcutBox.Checked)
        {
            SetProgress(84, "Creating Start Menu shortcut...");
            string startMenuFolder = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.CommonStartMenu),
                "Programs",
                "SnapBack");
            Directory.CreateDirectory(startMenuFolder);
            CreateShortcut(Path.Combine(startMenuFolder, "SnapBack.lnk"), Path.Combine(installPath, "SnapBack.exe"), installPath);
        }

        if (_desktopShortcutBox.Checked)
        {
            SetProgress(92, "Creating desktop shortcut...");
            string desktop = Environment.GetFolderPath(Environment.SpecialFolder.CommonDesktopDirectory);
            CreateShortcut(Path.Combine(desktop, "SnapBack.lnk"), Path.Combine(installPath, "SnapBack.exe"), installPath);
        }

        SetProgress(98, "Finalizing installation...");
    }

    private void WritePayload(string resourceName, string destination, int progress)
    {
        SetProgress(progress, "Installing " + Path.GetFileName(destination) + "...");

        using Stream? resource = Assembly.GetExecutingAssembly().GetManifestResourceStream(resourceName);
        if (resource == null)
        {
            throw new InvalidOperationException("Missing installer resource: " + resourceName);
        }

        using FileStream output = File.Create(destination);
        resource.CopyTo(output);
    }

    private static string ReadEmbeddedText(string resourceName)
    {
        using Stream? resource = Assembly.GetExecutingAssembly().GetManifestResourceStream(resourceName);
        if (resource == null)
        {
            return "";
        }

        using StreamReader reader = new(resource);
        return reader.ReadToEnd();
    }

    private static void CreateShortcut(string shortcutPath, string targetPath, string workingDirectory)
    {
        Type? shellType = Type.GetTypeFromProgID("WScript.Shell");
        if (shellType == null)
        {
            throw new InvalidOperationException("Windows Script Host is unavailable.");
        }

        dynamic shell = Activator.CreateInstance(shellType)!;
        dynamic shortcut = shell.CreateShortcut(shortcutPath);
        shortcut.TargetPath = targetPath;
        shortcut.WorkingDirectory = workingDirectory;
        shortcut.Description = "SnapBack";
        shortcut.IconLocation = targetPath + ",0";
        shortcut.Save();
    }

    private void SetProgress(int percent, string detail)
    {
        if (InvokeRequired)
        {
            Invoke(new Action(() => SetProgress(percent, detail)));
            return;
        }

        _progressBar.Value = Math.Clamp(percent, 0, 100);
        _progressLabel.Text = _progressBar.Value + "%";
        AddDetail(detail);
    }

    private void AddDetail(string detail)
    {
        if (InvokeRequired)
        {
            Invoke(new Action(() => AddDetail(detail)));
            return;
        }

        _detailsBox.AppendText(detail + Environment.NewLine);
    }
}
