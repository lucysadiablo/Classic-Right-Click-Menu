using System;
using System.Diagnostics;
using System.Drawing;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;

class ClassicMenu
{
    const string Root = @"Software\Classes\CLSID\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}";
    const string Title = "Classic Right-Click Menu";

    [STAThread]
    static void Main()
    {
        SetProcessDPIAware();
        Application.EnableVisualStyles();
        try
        {
            bool enabled;
            using (RegistryKey k = Registry.CurrentUser.OpenSubKey(Root + @"\InprocServer32"))
                enabled = k != null && "".Equals(k.GetValue(""));

            string question = enabled
                ? "The classic menu is already turned on.\n\nDo you want to go back to the Windows 11 menu?"
                : "Do you want to restore the classic right-click menu?";

            if (!Ask("WARNING: This changes the Windows registry.\nUse at your own risk.\n\n" + question))
                return;

            if (enabled)
                Registry.CurrentUser.DeleteSubKeyTree(Root, false);
            else
                using (RegistryKey k = Registry.CurrentUser.CreateSubKey(Root + @"\InprocServer32"))
                    k.SetValue("", "", RegistryValueKind.String);

            if (Ask("Done. Restart Windows Explorer now to apply the change?\n\n" +
                    "Your taskbar will disappear briefly and open folder windows will close. " +
                    "Finish any file copies first.\n\nChoose No to apply it at your next sign-in."))
                RestartExplorer();
        }
        catch (Exception ex)
        {
            MessageBox.Show("Something went wrong:\n" + ex.Message, Title,
                MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    [System.Runtime.InteropServices.DllImport("user32.dll")]
    static extern bool SetProcessDPIAware();

    static bool Ask(string text)
    {
        Color blue = Color.FromArgb(0, 95, 184);
        using (Form f = new Form())
        {
            f.Text = Title;
            f.Font = new Font("Segoe UI Semibold", 13F);
            f.BackColor = Color.White;
            f.ForeColor = Color.FromArgb(25, 25, 25);
            f.FormBorderStyle = FormBorderStyle.FixedDialog;
            f.MaximizeBox = f.MinimizeBox = false;
            f.StartPosition = FormStartPosition.CenterScreen;
            f.AutoSize = true;
            f.AutoSizeMode = AutoSizeMode.GrowAndShrink;

            TableLayoutPanel panel = new TableLayoutPanel();
            panel.AutoSize = true;
            panel.ColumnCount = 1;
            panel.Padding = new Padding(28);

            Label header = new Label();
            header.Text = Title;
            header.Font = new Font("Segoe UI", 18F, FontStyle.Bold);
            header.ForeColor = blue;
            header.AutoSize = true;
            header.Margin = new Padding(0, 0, 0, 18);

            Label body = new Label();
            body.Text = text;
            body.AutoSize = true;
            body.MaximumSize = new Size((int)(520 * f.CreateGraphics().DpiX / 96), 0);

            FlowLayoutPanel row = new FlowLayoutPanel();
            row.AutoSize = true;
            row.Anchor = AnchorStyles.Right;
            row.Margin = new Padding(0, 28, 0, 0);

            Button yes = MakeButton("Yes", DialogResult.Yes, blue, Color.White, blue);
            Button no = MakeButton("No", DialogResult.No, Color.White, blue, blue);
            row.Controls.Add(yes);
            row.Controls.Add(no);

            panel.Controls.Add(header);
            panel.Controls.Add(body);
            panel.Controls.Add(row);
            f.Controls.Add(panel);

            MenuItem file = new MenuItem("&File");
            file.MenuItems.Add("E&xit", delegate { Environment.Exit(0); });
            MenuItem about = new MenuItem("&About");
            about.MenuItems.Add("About This Program", delegate
            {
                ShowAbout(f);
            });
            f.Menu = new MainMenu(new MenuItem[] { file, about });
            f.CancelButton = no;
            f.ActiveControl = no;

            return f.ShowDialog() == DialogResult.Yes;
        }
    }

    static void ShowAbout(Form owner)
    {
        Color blue = Color.FromArgb(0, 95, 184);
        using (Form f = new Form())
        {
            f.Text = "About This Program";
            f.Font = new Font("Segoe UI Semibold", 13F);
            f.BackColor = Color.White;
            f.ForeColor = Color.FromArgb(25, 25, 25);
            f.FormBorderStyle = FormBorderStyle.FixedDialog;
            f.MaximizeBox = f.MinimizeBox = false;
            f.StartPosition = FormStartPosition.CenterParent;
            f.AutoSize = true;
            f.AutoSizeMode = AutoSizeMode.GrowAndShrink;

            TableLayoutPanel panel = new TableLayoutPanel();
            panel.AutoSize = true;
            panel.ColumnCount = 1;
            panel.Padding = new Padding(28);

            Label header = new Label();
            header.Text = Title;
            header.Font = new Font("Segoe UI", 18F, FontStyle.Bold);
            header.ForeColor = blue;
            header.AutoSize = true;
            header.Margin = new Padding(0, 0, 0, 18);

            Label body = new Label();
            body.Text = "Written By C. Williams\nVersion 0.2";
            body.AutoSize = true;

            Button ok = MakeButton("OK", DialogResult.OK, blue, Color.White, blue);
            ok.Anchor = AnchorStyles.Right;
            ok.Margin = new Padding(0, 28, 0, 0);

            panel.Controls.Add(header);
            panel.Controls.Add(body);
            panel.Controls.Add(ok);
            f.Controls.Add(panel);
            f.AcceptButton = ok;
            f.CancelButton = ok;

            f.ShowDialog(owner);
        }
    }

    static Button MakeButton(string text, DialogResult result, Color back, Color fore, Color accent)
    {
        Button b = new Button();
        b.Text = text;
        b.DialogResult = result;
        b.BackColor = back;
        b.ForeColor = fore;
        b.Font = new Font("Segoe UI", 12F, FontStyle.Bold);
        b.FlatStyle = FlatStyle.Flat;
        b.FlatAppearance.BorderColor = accent;
        b.FlatAppearance.BorderSize = 2;
        b.AutoSize = true;
        b.MinimumSize = new Size(120, 46);
        b.Margin = new Padding(12, 0, 0, 0);
        b.Cursor = Cursors.Hand;
        return b;
    }

    static void RestartExplorer()
    {
        int session = Process.GetCurrentProcess().SessionId;
        foreach (Process p in Process.GetProcessesByName("explorer"))
            if (p.SessionId == session) { p.Kill(); p.WaitForExit(5000); }

        Thread.Sleep(3000);
        foreach (Process p in Process.GetProcessesByName("explorer"))
            if (p.SessionId == session) return;
        Process.Start("explorer.exe");
    }
}
