using System.IO;
using System.Windows;
using System.Diagnostics;

class Boot
{
    [STAThread]
    static int Main(string[] args)
    {
        if(args.Contains("--fixture"))return MonitorRun.Fixture(args);
        if(args.Length==2 && args[0]=="--ui-check"){
            Project.Home=args[1];
            Directory.CreateDirectory(Project.Home);
            try{
                var app=new Application();
                var desk=new Desk{ShowInTaskbar=false,Left=-5000,Top=-5000,WindowStartupLocation=WindowStartupLocation.Manual};
                desk.Loaded+=async(_,_)=>{
                    try{await desk.Probe();app.Shutdown(0);}
                    catch(Exception ex){File.WriteAllText(Path.Combine(Project.Home,"error.txt"),ex.ToString());app.Shutdown(1);}
                };
                return app.Run(desk);
            }catch(Exception ex){File.WriteAllText(Path.Combine(Project.Home,"error.txt"),ex.ToString());return 2;}
        }
        if(args.Length==3 && args[0]=="--validate")return Validate(args[1],args[2]).GetAwaiter().GetResult();
        try{
            Directory.CreateDirectory(Project.Home);
            return new Application().Run(new Desk());
        }catch(Exception ex){MessageBox.Show(ex.ToString(),"AutoQA");return 2;}
    }
    static async Task<int> Validate(string source,string home)
    {
        Project.Home=home;
        Directory.CreateDirectory(home);
        void Log(string t){lock(typeof(Boot))File.AppendAllText(Path.Combine(home,"verify.log"),t+"\n");}
        try{
            var engine=Project.Engine(source);
            Log(engine);
            var up=Project.Prepare(source,home,Log,CancellationToken.None);
            File.WriteAllText(Path.Combine(home,"project.txt"),up);
            foreach(var mode in new[]{"ok","error","exit","hang","stop"}){
                var c=new Config{Output=home,Game=Environment.ProcessPath!,Args=["--fixture",mode=="stop"?"hang":mode],Cycles=1,Sessions=1,SilenceSeconds=2,StartupSeconds=15};
                using var stop=new CancellationTokenSource();
                if(mode=="stop")stop.CancelAfter(850);
                var runner=new MonitorRun{Log=Log,Update=(n,cycles,errors,fps,mb)=>Log($"{mode} {n} {cycles} {errors} {fps} {mb}")};
                var result=runner.Execute(c,"QA "+mode,stop.Token);
                if(result!=(mode=="ok"?0:mode=="stop"?130:1))throw new Exception("Failed "+mode);
                var data=File.ReadAllText(Path.Combine(runner.Root,"summary.json"));
                if(!data.Contains(mode switch{"ok"=>"Passed","error"=>"CharacterStuck","exit"=>"AbnormalExit","hang"=>"HeartbeatTimeout",_=>"Stopped"}))throw new Exception(data);
            }
            await Project.Build(up,engine,Log,CancellationToken.None);
            Log("PASS checks + build");return 0;
        }catch(Exception e){Log(e.ToString());return 1;}
    }
}

