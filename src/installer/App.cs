using System;
using System.Drawing;
using System.IO;
using System.Threading.Tasks;
using System.Windows.Forms;
namespace ThresholdCrawlSetup {
 static class Program {
  [STAThread] static void Main(){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);try{Application.Run(new SetupForm(Engine.Embedded()));}catch(Exception e){MessageBox.Show(e.Message,"ThresholdCrawl Setup",MessageBoxButtons.OK,MessageBoxIcon.Error);}}
 }
 class SetupForm:Form {
  readonly Engine engine;TextBox folder;Label status;Button install,remove,browse,detect;bool busy;
  public SetupForm(Engine e){
   engine=e;Text="ThresholdCrawl Setup";ClientSize=new Size(640,380);MinimumSize=new Size(656,419);MaximumSize=new Size(656,419);MaximizeBox=false;StartPosition=FormStartPosition.CenterScreen;BackColor=Color.FromArgb(246,247,249);Font=new Font("Segoe UI",10);
   var title=new Label{Text="Continuous crawl · Steady view",AutoSize=true,Location=new Point(26,24),Font=new Font("Segoe UI",18,FontStyle.Bold)};Controls.Add(title);
   Controls.Add(new Label{Text="ThresholdCrawl v"+Engine.Version+"  •  Steam edition • Test release",AutoSize=true,Location=new Point(28,64),ForeColor=Color.DimGray});
   Controls.Add(new Label{Text="Game folder",AutoSize=true,Location=new Point(28,108)});
   folder=new TextBox{Location=new Point(28,134),Size=new Size(478,28)};Controls.Add(folder);
   browse=new Button{Text="Browse…",Location=new Point(516,132),Size=new Size(96,30)};browse.Click+=(s,a)=>{using(var d=new FolderBrowserDialog{Description="Choose your Threshold game folder",SelectedPath=folder.Text})if(d.ShowDialog(this)==DialogResult.OK){folder.Text=d.SelectedPath;RefreshStatus();}};Controls.Add(browse);
   detect=new Button{Text="Find in Steam",Location=new Point(28,173),Size=new Size(136,30)};detect.Click+=(s,a)=>FindGame();Controls.Add(detect);
   status=new Label{Text="Looking for your Steam game…",Location=new Point(28,215),Size=new Size(584,42),ForeColor=Color.FromArgb(40,70,100)};Controls.Add(status);
   install=new Button{Text="Install / Update",Location=new Point(28,270),Size=new Size(278,44),BackColor=Color.FromArgb(33,87,157),ForeColor=Color.White,FlatStyle=FlatStyle.Flat};install.Click+=async(s,a)=>await Run(false);Controls.Add(install);
   remove=new Button{Text="Remove mod",Location=new Point(324,270),Size=new Size(288,44)};remove.Click+=async(s,a)=>await Run(true);Controls.Add(remove);
   Controls.Add(new Label{Text="Close the game first. Your saves and Steam files are left alone.",Location=new Point(28,333),Size=new Size(584,30),ForeColor=Color.DimGray});
   folder.Leave+=(s,a)=>RefreshStatus();Shown+=(s,a)=>FindGame();
  }
  void RefreshStatus(){if(!busy)status.Text=engine.Status(folder.Text);}
  void FindGame(){try{var games=Engine.FindGames();if(games.Count>0)folder.Text=games[0];RefreshStatus();}catch(Exception e){status.Text=e.Message;}}
  async Task Run(bool uninstall){
   string root=folder.Text;
   if(uninstall&&MessageBox.Show(this,"Remove ThresholdCrawl from this game? Your saves will be kept.","Remove mod",MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes)return;
   busy=true;install.Enabled=remove.Enabled=browse.Enabled=detect.Enabled=folder.Enabled=false;UseWaitCursor=true;status.Text=uninstall?"Removing ThresholdCrawl…":"Checking game version and installing…";
   try{string result=await Task.Run(()=>uninstall?engine.Remove(root):engine.Install(root));status.Text=uninstall?"ThresholdCrawl has been removed.":"Installed — ready to play through Steam.";MessageBox.Show(this,result,"ThresholdCrawl Setup",MessageBoxButtons.OK,MessageBoxIcon.Information);}
   catch(Exception e){status.Text="No successful change. See the message for details.";MessageBox.Show(this,e.Message,"ThresholdCrawl Setup",MessageBoxButtons.OK,MessageBoxIcon.Warning);}
   finally{busy=false;install.Enabled=remove.Enabled=browse.Enabled=detect.Enabled=folder.Enabled=true;UseWaitCursor=false;}
  }
  protected override void OnFormClosing(FormClosingEventArgs e){if(busy)e.Cancel=true;base.OnFormClosing(e);}
 }
}
