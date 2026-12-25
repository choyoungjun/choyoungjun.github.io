using System.IO;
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
class MonitorRun
{
    readonly List<RunInfo> Runs=[];
    public string Root="";
    string Build="";
    CancellationToken token;
    bool Stop=>token.IsCancellationRequested;
    static readonly JsonSerializerOptions Options=new(){WriteIndented=true};
    public Action<string> Log=delegate{};
    public Action<int,int,int,double,double> Update=delegate{};
    public Action<string> Report=delegate{};
    public int Execute(Config c,string name,CancellationToken ct)
    {
        token=ct;
        Build=name;
        Root=Path.Combine(c.Output,DateTime.Now.ToString("yyyyMMdd-HHmmss-fff")+"-"+Environment.ProcessId);
        Directory.CreateDirectory(Root);
        Save(c);
        Report(Path.Combine(Root,"index.html"));
        int streak=0;
        for(int n=1; !Stop && (c.Sessions==0||n<=c.Sessions);n++)
        {
            var r=new RunInfo(n);
            Runs.Add(r);
            Log($"세션 {n} 시작 · 회차 목표 {c.Cycles}");
            Run(c,r);
            Save(c);
            Push(r);
            Log($"세션 {n} {r.State} · {r.Cycles}회 · 이슈 {r.Issues.Count}건");
            if(Stop||n==c.Sessions)break;
            streak=r.State=="Passed"?0:streak+1;
            if(streak>=c.FailureLimit){Log("연속 실패 상한에 도달했습니다.");break;}
            token.WaitHandle.WaitOne(TimeSpan.FromSeconds(c.PauseSeconds));
        }
        return Stop?130:Runs.Any(r=>r.State!="Passed"||r.Issues.Count>0)?1:0;
    }

    double fps,mb;
    void Push(RunInfo r)=>Update(r.Run,Runs.Sum(x=>x.Cycles),Runs.Sum(x=>x.Issues.Count),fps,mb);

    void Run(Config c,RunInfo r)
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
        long logOffset=0;
        string partial="";
        void ScanLog(bool final)
        {
            if(!File.Exists(log))return;
            try{
                using var f=new FileStream(log,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete);
                if(f.Length<logOffset){logOffset=0;partial="";}
                if(f.Length==logOffset && !final)return;
                f.Position=logOffset;
                using var reader=new StreamReader(f);
                var lines=(partial+reader.ReadToEnd()).Split('\n');
                logOffset=f.Position;
                partial=final?"":lines[^1];
                foreach(var line in lines.Take(lines.Length-(final?0:1))){
                    string? code=line.Contains("Fatal error",StringComparison.OrdinalIgnoreCase)||
                        line.Contains("Unhandled Exception:")?"Crash":
                        line.Contains("Ensure condition failed")?"Ensure":
                        line.Contains("Accessed None")||line.Contains("Blueprint Runtime Error")?"Blueprint":
                        line.Contains(": Error:")?"UEError":null;
                    if(code==null || (code=="Crash"&&r.Issues.Any(i=>i.Code=="Crash")))continue;
                    string detail=line[..Math.Min(600,line.Length)].Trim();
                    r.Add(code,detail);
                    if(r.Issues.Count<=10)Log(code+" · "+detail);
                }
            }catch(IOException ex){if(final)Log("로그 읽기 실패 · "+ex.Message);}
        }
        bool launched=false;
        try
        {
            fps=mb=0; Push(r); launched=process.Start();
            double last=0,saveAt=0;
            long offset=0;
            string pending="";
            while(true)
            {
                r.Seconds=(int)clock.Elapsed.TotalSeconds;
                bool exited=process.HasExited;
                int before=r.Issues.Count;
                ScanLog(false);
                if(before!=r.Issues.Count)Push(r);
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
                        using(var evt=JsonDocument.Parse(line)){
                            var j=evt.RootElement;
                            if(j.GetProperty("type").GetString()=="pulse"){
                                fps=j.GetProperty("fps").GetDouble(); mb=j.GetProperty("mb").GetDouble();
                            }else Log(j.GetProperty("code").GetString()+"  "+(j.TryGetProperty("detail",out var msg)?msg.ToString():""));
                        }
                        Push(r);
                        last=clock.Elapsed.TotalSeconds;
                    }
                }
                if(r.State!="Running")
                {
                    for(int k=0;k<60&&!Stop&&!process.WaitForExit(250);k++){}
                    if(!process.HasExited) r.Add("ShutdownTimeout");
                    else if(process.ExitCode!=0) r.Add("AbnormalExit",process.ExitCode.ToString());
                    if(r.State=="Passed" && r.Cycles!=c.Cycles) r.Add("IncompleteCycles");
                    break;
                }
                if(exited){r.Add(process.ExitCode==0?"UnexpectedExit":"AbnormalExit",process.ExitCode.ToString());break;}
                if(Stop)break;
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
                if(!process.HasExited) {try{process.Kill(true);}catch(InvalidOperationException) when(process.HasExited){}}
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
                    if(kind!="Ensure") r.Issues.RemoveAll(i=>i.Code=="UnexpectedExit" || i.Code=="Crash");
                    Log(kind+" · "+msg);
                    r.Add(kind=="Ensure"?"Ensure":"Crash",msg[..Math.Min(800,msg.Length)]+" · "+Field("PCallStackHash"),Field("TimeOfCrash")!=""?File.GetLastWriteTimeUtc(file).ToString("s"):"");
                    string src=Path.GetDirectoryName(file)!;
                    if(!File.Exists(log) && File.Exists(Path.Combine(src,"game.log"))) File.Copy(Path.Combine(src,"game.log"),log);
                    if(File.Exists(Path.Combine(src,"UEMinidump.dmp"))) File.Copy(Path.Combine(src,"UEMinidump.dmp"),Path.Combine(dir,"UEMinidump.dmp"),true);
                    File.Copy(file,Path.Combine(dir,"CrashContext.runtime-xml"),true);
                }
                catch(Exception ex){r.Add("CrashReadError",ex.Message);}
            }
        }
        ScanLog(true);
        foreach(var issue in r.Issues.Where(i=>i.Code is "AbnormalExit" or "UnexpectedExit" or "NoTelemetry" or "RunnerError" or "HeartbeatTimeout" or "SessionTimeout" or "ShutdownTimeout" or "IncompleteCycles" or "CrashReadError").Take(10))Log(issue.Code+" · "+issue.Detail);
        if(Stop){r.State="Stopped";return;}
        if(r.State!="Passed"||r.Issues.Any(x=>x.Code!="LowFPS"&&x.Code!="MemoryGrowth")) r.State="Failed";
    }
    void Save(Config c)
    {
        static string H(string s)=>WebUtility.HtmlEncode(s);
        void Write(string name,string data)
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
</style><main><header><small>SKOTOS / AUTO QA</small><h1>자동 플레이 리포트</h1>
""");
        b.Append($"{H(Build)} · {H(c.Plan==""?(c.Args.Contains("-QASmoke")?"연결 확인":"자동 플레이"):c.Plan)} · Seed {c.Seed} · {DateTime.Now:yyyy-MM-dd HH:mm:ss}</header><div class=stats>");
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
        b.Append("</table></section><h2>세션별 실행 결과</h2><section><table><tr><th>세션</th><th>상태</th><th>시간</th><th>회차</th><th>최근 행동</th><th>최저 FPS</th><th>최대 MB</th><th>이슈</th><th>원본</th></tr>");
        foreach(var r in Runs)
        {
            b.Append($"<tr><td>#{r.Run}</td><td class={r.State}>{r.State}</td><td>{r.Seconds}s</td><td>{r.Cycles}</td><td>{H(r.Action)}</td><td>{r.MinFPS?.ToString("F1")??"—"}</td><td>{r.PeakMB:F0}</td><td>{r.Issues.Count}</td><td>");
            foreach(var name in new[]{"events.jsonl","game.log","CrashContext.runtime-xml","UEMinidump.dmp"})
            {
                var path=$"run-{r.Run:D4}/{name}";
                if(File.Exists(Path.Combine(Root,path))) b.Append($"<a href='{path}'>{name}</a> ");
            }
            b.Append("</td></tr>");
        }
        b.Append("</table></section><footer>성능 경고가 있는 통과 세션도 CI에서 이슈로 처리합니다. 로그 오류는 실행 중 수집하며 확인 시점의 행동과 시각을 표시합니다. 그룹별 처음 30건만 펼쳐집니다. <a href='summary.json'>전체 JSON</a></footer></main></html>");
        Write("summary.json",JsonSerializer.Serialize(new{Build,c.Seed,c.Plan,Runs},Options));
        Write("index.html",b.ToString());
    }

    // A separate child process exercises the real runner without a game or an account.
    public static int Fixture(string[] args)
    {
        string Get(string key)=>args.First(a=>a.StartsWith(key))[key.Length..];
        string dir=Get("-QAOut=");
        void Event(string type,string code,string detail="")=>File.AppendAllText(Path.Combine(dir,"events.jsonl"),
            JsonSerializer.Serialize(new{type,code,detail,map="Test",fps=58,mb=384})+"\n");
        Event("start","fixture");
        Event("begin","QA.Action.Move"); Event("pulse","Alive");
        if(args.Contains("demo")){
            for(int i=0;i<7;i++){Thread.Sleep(550);File.AppendAllText(Path.Combine(dir,"events.jsonl"),JsonSerializer.Serialize(new{type="pulse",code="Alive",fps=60-i%3,mb=398+i*3})+"\n");}
        }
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





