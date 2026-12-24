using System.Diagnostics;
using System.Net;
using System.Text;
using System.Text.Json;
using System.Text.RegularExpressions;

class Config
{
    public string Game {get;set;} = "";
    public string[] Args {get;set;} = [];
    public string Plan {get;set;} = "";
    public bool IsolateUserDir {get;set;} = true;
    public string Output {get;set;} = "Reports";
    public int Sessions {get;set;} = 3;
    public int Cycles {get;set;} = 10;
    public int Seed {get;set;} = 42;
    public int StartupSeconds {get;set;} = 120;
    public int SilenceSeconds {get;set;} = 45;
    public int SessionSeconds {get;set;} = 1800;
    public int PauseSeconds {get;set;} = 5;
    public int FailureLimit {get;set;} = 5;
}
record Finding(int Run,string Code,string Action,string Map,string Detail,string Utc,string Pos);
class RunInfo(int n)
{
    public int Run {get;}=n;
    public string State {get;set;}="Running";
    public int Cycles {get;set;}
    public int Passed {get;set;}
    public double PeakMB {get;set;}
    public double? MinFPS {get;set;}
    public string Map {get;set;}="";
    public string Pos {get;set;}="";
    public string Action {get;set;}="";
    public int Seconds {get;set;}
    public int? ExitCode {get;set;}
    public List<Finding> Issues {get;}=[];
    public void Add(string code,string detail="",string utc="")
    {
        Issues.Add(new(Run,code,Action,Map,detail,utc==""?DateTime.UtcNow.ToString("s"):utc,Pos));
    }
    public void Parse(string line)
    {
        using var d=JsonDocument.Parse(line);
        var j=d.RootElement;
        string Get(string k)=>j.TryGetProperty(k,out var x)?x.ToString():"";
        var type=Get("type");
        Map=Get("map"); Pos=Get("pos");
        switch(type)
        {
            case "begin": Action=Get("code"); break;
            case "issue": Add(Get("code"),Get("detail"),Get("utc")); break;
            case "pass": Passed++; break;
            case "cycle": Cycles++; break;
            case "pulse":
                var fps=j.GetProperty("fps").GetDouble();
                MinFPS=Math.Min(MinFPS??fps,fps);
                PeakMB=Math.Max(PeakMB,j.GetProperty("mb").GetDouble());
                break;
            case "done": State=Get("code")=="Passed"?"Passed":"Failed"; break;
        }
    }
}
class Program
{
    static readonly List<RunInfo> Runs=[];
    static string Root="";
    static string Build=Environment.GetEnvironmentVariable("BUILD_TAG")??"Local";
    static volatile bool Stop;
    static readonly JsonSerializerOptions Options=new(){WriteIndented=true,PropertyNameCaseInsensitive=true,
        UnmappedMemberHandling=System.Text.Json.Serialization.JsonUnmappedMemberHandling.Disallow};

    static int Main(string[] args)
    {
        if(args.Contains("--fixture")) return Fixture(args);
        if(args.Length!=1) { Console.Error.WriteLine("AutoQA.exe settings.json"); return 2; }
        try
        {
            var cfg=Path.GetFullPath(args[0]);
            Directory.SetCurrentDirectory(Path.GetDirectoryName(cfg)!);
            var c=JsonSerializer.Deserialize<Config>(File.ReadAllText(cfg),Options)!;
            c.Game=Path.GetFullPath(c.Game);
            if(!File.Exists(c.Game)||c.Cycles<1||c.Sessions<0||c.FailureLimit<1||c.PauseSeconds<0||
                Math.Min(c.StartupSeconds,Math.Min(c.SilenceSeconds,c.SessionSeconds))<1)
                throw new ArgumentException("Check Game, Cycles, Sessions, FailureLimit and timeouts.");
            Root=Path.GetFullPath(Path.Combine(c.Output,DateTime.Now.ToString("yyyyMMdd-HHmmss")+"-"+Environment.ProcessId));
            Directory.CreateDirectory(Root);
            Console.WriteLine(Path.Combine(Root,"index.html"));
            Console.CancelKeyPress+=(_,e)=>{e.Cancel=true; Stop=true;};
            int streak=0;
            for(int n=1; !Stop && (c.Sessions==0||n<=c.Sessions); n++)
            {
                var r=new RunInfo(n);
                Runs.Add(r);
                Run(c,r);
                Save(c);
                Console.WriteLine($"#{n} {r.State} cycles={r.Cycles} issues={r.Issues.Count}");
                streak=r.State=="Passed"?0:streak+1;
                if(streak>=c.FailureLimit||n==c.Sessions) break;
                for(int i=0;i<c.PauseSeconds&&!Stop;i++) Thread.Sleep(1000);
            }
            return Stop?130:Runs.Any(r=>r.State!="Passed"||r.Issues.Count>0)?1:0;
        }
        catch(Exception ex){Console.Error.WriteLine(ex.Message);return 2;}
    }

    static void Run(Config c,RunInfo r)
    {
        string dir=Directory.CreateDirectory(Path.Combine(Root,$"run-{r.Run:D4}")).FullName;
        string events=Path.Combine(dir,"events.jsonl"),log=Path.Combine(dir,"game.log");
        var info=new ProcessStartInfo(c.Game){UseShellExecute=false,WorkingDirectory=Path.GetDirectoryName(c.Game)!};
        foreach(var arg in c.Args) info.ArgumentList.Add(arg);
        foreach(var arg in new[]{"-SkotosQA","-QAExit","-unattended","-nosplash","-NoCrashDialog",
            "-QAOut="+dir,"-abslog="+log,"-QASeed="+c.Seed,"-QACycles="+c.Cycles})
            info.ArgumentList.Add(arg);
        if(c.IsolateUserDir) info.ArgumentList.Add("-UserDir="+Path.Combine(dir,"User"));
        if(c.Plan.Length>0) info.ArgumentList.Add("-QAPlan="+c.Plan);
        var clock=Stopwatch.StartNew();
        using var process=new Process{StartInfo=info};
        bool launched=false;
        try
        {
            launched=process.Start();
            double last=0,saveAt=0;
            long offset=0;
            string pending="";
            while(true)
            {
                r.Seconds=(int)clock.Elapsed.TotalSeconds;
                bool exited=process.HasExited;
                if(File.Exists(events))
                {
                    using var f=new FileStream(events,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete);
                    f.Position=offset;
                    using var reader=new StreamReader(f);
                    pending+=reader.ReadToEnd();
                    offset=f.Position;
                    int split;
                    while((split=pending.IndexOf('\n'))>=0)
                    {
                        var line=pending[..split].TrimStart('\uFEFF');
                        pending=pending[(split+1)..];
                        if(string.IsNullOrWhiteSpace(line)) continue;
                        r.Parse(line);
                        last=clock.Elapsed.TotalSeconds;
                    }
                }
                if(r.State!="Running")
                {
                    if(!process.WaitForExit(15000)) r.Add("ShutdownTimeout");
                    else if(process.ExitCode!=0) r.Add("AbnormalExit",process.ExitCode.ToString());
                    if(r.State=="Passed" && r.Cycles!=c.Cycles) r.Add("IncompleteCycles");
                    break;
                }
                if(exited){r.Add(process.ExitCode==0?"UnexpectedExit":"AbnormalExit",process.ExitCode.ToString());break;}
                if(Stop){r.Add("Stopped");break;}
                if(last==0 && r.Seconds>=c.StartupSeconds){r.Add("NoTelemetry");break;}
                if(last>0 && r.Seconds-last>=c.SilenceSeconds){r.Add("HeartbeatTimeout");break;}
                if(r.Seconds>=c.SessionSeconds){r.Add("SessionTimeout");break;}
                if(r.Seconds>=saveAt){Save(c); saveAt=r.Seconds+30;}
                Thread.Sleep(250);
            }
        }
        catch(Exception ex){r.Add("RunnerError",ex.Message);}
        finally
        {
            if(launched)
            {
                if(!process.HasExited) process.Kill(true);
                if(process.WaitForExit(5000)) r.ExitCode=process.ExitCode;
            }
            r.Seconds=(int)clock.Elapsed.TotalSeconds;
        }
        // UE may return zero after its own exception handler runs.
        var user=Path.Combine(dir,"User");
        if(c.IsolateUserDir && Directory.Exists(user))
        {
            var opts=new EnumerationOptions{RecurseSubdirectories=true,AttributesToSkip=FileAttributes.ReparsePoint,IgnoreInaccessible=true};
            foreach(var file in Directory.EnumerateFiles(user,"CrashContext.runtime-xml",opts))
            {
                try
                {
                    using var xml=System.Xml.XmlReader.Create(file,new System.Xml.XmlReaderSettings{
                        DtdProcessing=System.Xml.DtdProcessing.Prohibit,XmlResolver=null,MaxCharactersInDocument=16000000});
                    var doc=System.Xml.Linq.XDocument.Load(xml);
                    string Field(string name)=>doc.Descendants(name).FirstOrDefault()?.Value.Trim()??"";
                    var msg=Field("ErrorMessage");
                    var kind=Field("CrashType");
                    if(kind!="Ensure") r.Issues.RemoveAll(i=>i.Code=="UnexpectedExit");
                    r.Add(kind=="Ensure"?"Ensure":"Crash",msg[..Math.Min(800,msg.Length)]+" · "+Field("PCallStackHash"),Field("TimeOfCrash")!=""?File.GetLastWriteTimeUtc(file).ToString("s"):"");
                    string src=Path.GetDirectoryName(file)!;
                    if(!File.Exists(log) && File.Exists(Path.Combine(src,"game.log"))) File.Copy(Path.Combine(src,"game.log"),log);
                    if(File.Exists(Path.Combine(src,"UEMinidump.dmp"))) File.Copy(Path.Combine(src,"UEMinidump.dmp"),Path.Combine(dir,"UEMinidump.dmp"),true);
                    File.Copy(file,Path.Combine(dir,"CrashContext.runtime-xml"),true);
                }
                catch(Exception ex){r.Add("CrashReadError",ex.Message);}
            }
        }
        if(File.Exists(log))
        {
            foreach(var line in File.ReadLines(log))
            {
                string? code=line.Contains("Fatal error",StringComparison.OrdinalIgnoreCase)||
                    line.Contains("Unhandled Exception:")?"Crash":
                    line.Contains("Ensure condition failed")?"Ensure":
                    line.Contains("Accessed None")||line.Contains("Blueprint Runtime Error")?"Blueprint":
                    line.Contains(": Error:")?"UEError":null;
                if(code!=null && !(code=="Crash" && r.Issues.Any(i=>i.Code=="Crash")))r.Add(code,line[..Math.Min(600,line.Length)]);
            }
        }
        if(r.State!="Passed"||r.Issues.Any(x=>x.Code!="LowFPS"&&x.Code!="MemoryGrowth")) r.State="Failed";
    }
    static void Save(Config c)
    {
        static string H(string s)=>WebUtility.HtmlEncode(s);
        static void Write(string name,string data)
        {
            var path=Path.Combine(Root,name);
            File.WriteAllText(path+".tmp",data);
            File.Move(path+".tmp",path,true);
        }
        var issues=Runs.SelectMany(x=>x.Issues).ToList();
        var groups=issues.GroupBy(x=>(x.Code,x.Action,x.Map,
            Pattern:Regex.Replace(x.Detail,@"^\[.*?\]\[.*?\]|0x[0-9a-fA-F]+|\d+","#")))
            .OrderByDescending(g=>g.Count()).ToList();
        var b=new StringBuilder("""
<!doctype html><html lang="ko"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>SKOTOS / AutoQA</title>
<style>
*{box-sizing:border-box}body{background:#f2f5f8;color:#15233b;font:15px/1.6 system-ui,sans-serif;margin:0}
main{max-width:1140px;margin:auto;padding:4vw}header{background:#14263e;color:white;padding:28px;border-radius:18px}
small{color:#78e1cb;font-weight:700;letter-spacing:2px}h1{margin:6px 0;font-size:30px}h2{margin:32px 0 12px;font-size:20px}
section{overflow:auto;background:white;border-radius:14px}table{width:100%;border-collapse:collapse;text-align:left}
td,th{padding:13px;border-bottom:1px solid #e2e8ee;vertical-align:top}th{color:#566780;white-space:nowrap}
a{color:#1659b3}details{min-width:240px;overflow-wrap:anywhere}summary{cursor:pointer}em{font-style:normal;color:#b32843}
.stats{display:grid;grid-template-columns:repeat(auto-fit,minmax(125px,1fr));gap:12px;margin-top:18px}
.stats div{background:white;padding:16px;border-radius:12px;color:#516177}b{display:block;font-size:26px;color:#132542}
.Passed{color:#087363}.Failed{color:#ba2848}footer{margin-top:18px;color:#53627a}
</style><main><header><small>SKOTOS / AUTO QA</small><h1>자동 플레이 테스트</h1>
""");
        b.Append($"{H(Build)} · {H(c.Plan==""?(c.Args.Contains("-QASmoke")?"연결 확인":"기본 이동 테스트"):c.Plan)} · Seed {c.Seed} · {DateTime.Now:yyyy-MM-dd HH:mm:ss}</header><div class=stats>");
        void Card(string label,int n)=>b.Append($"<div>{label}<b>{n:N0}</b></div>");
        Card("완료 회차",Runs.Sum(r=>r.Cycles)); Card("통과 단계",Runs.Sum(r=>r.Passed));
        Card("실패 세션",Runs.Count(r=>r.State=="Failed"));Card("이슈 그룹",groups.Count);Card("발생 건수",issues.Count);
        b.Append("</div><h2>이슈별 집계</h2><section><table><tr><th>분류</th><th>건수</th><th>마지막 행동 / 맵</th><th>기록 · UTC</th></tr>");
        if(groups.Count==0)b.Append("<tr><td colspan=4>기록된 이슈가 없습니다.</td></tr>");
        foreach(var g in groups)
        {
            b.Append($"<tr><td><em>{H(g.Key.Code)}</em></td><td>{g.Count()}</td><td>{H(g.Key.Action)}<br>{H(g.Key.Map)}</td><td><details><summary>{H(g.First().Detail==""?"발생 기록":g.First().Detail)}</summary>");
            foreach(var x in g.Take(30))b.Append($"<p>#{x.Run} · {H(x.Utc)} · {H(x.Pos)}<br>{H(x.Detail)}</p>");
            b.Append("</details></td></tr>");
        }
        b.Append("</table></section><h2>세션별 실행 결과</h2><section><table><tr><th>세션</th><th>상태</th><th>시간</th><th>회차</th><th>최저 FPS</th><th>최대 MB</th><th>이슈</th><th>원본</th></tr>");
        foreach(var r in Runs)
        {
            b.Append($"<tr><td>#{r.Run}</td><td class={r.State}>{r.State}</td><td>{r.Seconds}s</td><td>{r.Cycles}</td><td>{r.MinFPS?.ToString("F1")??"—"}</td><td>{r.PeakMB:F0}</td><td>{r.Issues.Count}</td><td>");
            foreach(var name in new[]{"events.jsonl","game.log","CrashContext.runtime-xml","UEMinidump.dmp"})
            {
                var path=$"run-{r.Run:D4}/{name}";
                if(File.Exists(Path.Combine(Root,path))) b.Append($"<a href='{path}'>{name}</a> ");
            }
            b.Append("</td></tr>");
        }
        b.Append("</table></section><footer>성능 경고가 있는 통과 세션도 CI에서 이슈로 처리합니다. 로그 오류는 세션 종료 시 수집하며 마지막 행동과 수집 시각을 표시합니다. 그룹별 처음 30건만 펼쳐집니다. <a href='summary.json'>전체 JSON</a></footer></main></html>");
        Write("summary.json",JsonSerializer.Serialize(new{Build,c.Seed,c.Plan,Runs},Options));
        Write("index.html",b.ToString());
    }

    // A separate child process exercises the real runner without a game or an account.
    static int Fixture(string[] args)
    {
        string Get(string key)=>args.First(a=>a.StartsWith(key))[key.Length..];
        string dir=Get("-QAOut=");
        void Event(string type,string code,string detail="")=>File.AppendAllText(Path.Combine(dir,"events.jsonl"),
            JsonSerializer.Serialize(new{type,code,detail,map="Test",fps=58,mb=384})+"\n");
        Event("start","fixture");
        Event("begin","QA.Action.Move"); Event("pulse","Alive");
        if(args.Contains("hang")) Thread.Sleep(60000);
        if(args.Contains("exit")) return 17;
        if(args.Contains("error"))
        {
            File.WriteAllText(Get("-abslog="),"LogTest: Error: <test> 123\nLogTest: Error: <test> 456\n");
            Event("issue","CharacterStuck","좌표 변경 없음");
            Event("done","Failed"); return 0;
        }
        Event("pass","QA.Action.Move"); Event("cycle","Completed"); Event("done","Passed");
        return 0;
    }
}
