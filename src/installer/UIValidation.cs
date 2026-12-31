using System;
using System.Linq;
using System.Windows.Forms;
using ThresholdCrawlSetup;
class UIValidation {
 [STAThread] static void Main(){
  Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);
  using(var form=new SetupForm(Engine.Embedded())){
   form.CreateControl();form.PerformLayout();
   var buttons=form.Controls.OfType<Button>().ToList();
   if(buttons.Count!=4||!buttons.Any(b=>b.Text=="Install / Update")||!buttons.Any(b=>b.Text=="Remove mod"))throw new Exception("Expected installer buttons are missing.");
   if(form.Controls.Cast<Control>().Any(c=>!form.ClientRectangle.Contains(c.Bounds)))throw new Exception("A control is outside the installer window.");
   Console.WriteLine("PASS installer form constructed with all four buttons inside the window; no installation or removal performed.");
  }
 }
}
