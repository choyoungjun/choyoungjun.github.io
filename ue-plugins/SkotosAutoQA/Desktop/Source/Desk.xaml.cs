using System.IO;
using System.Diagnostics;
using System.Windows;
using System.Windows.Controls;
using Microsoft.Win32;
using System.Windows.Threading;
using System.Text.Json;

public partial class Desk : Window
{
    string Reports=>Path.Combine(Project.Home,"Reports");
    string Prefs=>Path.Combine(Project.Home,"preferences.json");
    string report="",staged="",source="",builtEngine="";
    CancellationTokenSource? cancel;
    readonly Stopwatch clock=new();
    bool ready,closing;
    public Desk()
    {
        InitializeComponent();
        ready=true;
        Directory.CreateDirectory(Reports);
        try{
            if(File.Exists(Prefs)){
                var pref=JsonSerializer.Deserialize<string[]>(File.ReadAllText(Prefs))!;
                FileBox.Text=pref[0]; EngineBox.Text=pref[1]; Cycles.Text=pref[2]; TimeoutBox.Text=pref[3];
                Plan.Text=pref[4];report=pref[5]; View.IsEnabled=File.Exists(report);
                if(pref.Length>=9){source=pref[6];staged=pref[7];builtEngine=pref[8];}
            }
        }catch{}
        RefreshMode();
        var timer=new DispatcherTimer{Interval=TimeSpan.FromSeconds(1)};
        timer.Tick+=(_,_)=>Elapsed.Text=clock.Elapsed.ToString(@"hh\:mm\:ss");
        timer.Start();
        Closing+=(_,e)=>{
            if(cancel!=null){closing=true;e.Cancel=true;cancel.Cancel();State.Text="●  정리 중";}else Save();
        };
        Log("테스트 시작을 누르면 설치와 빌드를 자동으로 진행합니다. 소스 변경 후에는 사본 생성 및 빌드를 선택하세요.");
        Log("신뢰하는 프로젝트와 실행 파일만 선택하세요. 원본 프로젝트는 수정하지 않습니다.");
    }
    void Save(){
        try{File.WriteAllText(Prefs,JsonSerializer.Serialize(new[]{FileBox.Text,EngineBox.Text,Cycles.Text,TimeoutBox.Text,Plan.Text,report,source,staged,builtEngine}));}
        catch(Exception ex){Log(ex.Message);}
    }
    void Log(string message){
        Dispatcher.InvokeAsync(()=>{
            if(Journal.Text.Length>70000)Journal.Text=Journal.Text[^45000..];
            Journal.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}\n");Journal.ScrollToEnd();
        });
    }
    void Changed(object sender,TextChangedEventArgs e){
        if(!ready)return;
        var path=FileBox.Text.Trim().Trim('"');
        if(File.Exists(path))EngineBox.Text=Project.Engine(path);
        Plan.Clear();
        RefreshMode();
    }
    void ModeChanged(object sender,SelectionChangedEventArgs e){if(ready)RefreshMode();}
    void RefreshMode(){
        bool demo=Mode.SelectedIndex==3,exe=FileBox.Text.Trim().Trim('"').EndsWith(".exe",StringComparison.OrdinalIgnoreCase);
        Profile.Text=demo?"모의 데이터":exe?"Development EXE":"UE 프로젝트  /  Pawn";
        EngineBox.IsEnabled=!demo&&!exe;
        Plan.IsEnabled=Mode.SelectedIndex<2;
        Cycles.IsEnabled=Mode.SelectedIndex<2;
        Rebuild.IsEnabled=cancel==null&&!demo&&!exe;
        Tip.Text=demo?"모의 프로세스가 FPS와 메모리, 오류 3건을 생성합니다.":exe?"AutoQA 플러그인을 포함해 빌드한 Development 실행 파일이 필요합니다.":"기본 시나리오는 Pawn 이동과 캐릭터 점프입니다. C++ 프로젝트와 Editor Target이 필요합니다.";
        if(Mode.SelectedIndex==1)Tip.Text+="  3세션 연속 실패 시 중단합니다.";
    }
    void Dropped(object sender,DragEventArgs e){
        if(cancel==null && e.Data.GetData(DataFormats.FileDrop) is string[] paths && paths.Length>0) FileBox.Text=paths[0];
    }
    void Browse(object s,RoutedEventArgs e){
        var dialog=new OpenFileDialog{Filter="Unreal 프로젝트 또는 게임|*.uproject;*.exe",Title="테스트 대상 선택"};
        if(dialog.ShowDialog(this)==true)FileBox.Text=dialog.FileName;
    }
    void BrowseEngine(object s,RoutedEventArgs e){
        var dialog=new OpenFolderDialog{Title="UE_5.7 또는 Engine 폴더"};
        if(dialog.ShowDialog(this)==true)EngineBox.Text=Directory.Exists(Path.Combine(dialog.FolderName,"Engine"))?Path.Combine(dialog.FolderName,"Engine"):dialog.FolderName;
    }
    void Open(string path){
        try{Process.Start(new ProcessStartInfo(path){UseShellExecute=true});}catch(Exception ex){Log(ex.Message);}
    }
    void ShowReport(object s,RoutedEventArgs e){
        if(File.Exists(report)&&report.EndsWith("index.html")&&Path.GetFullPath(report).StartsWith(Reports+"\\",StringComparison.OrdinalIgnoreCase))Open(report);
    }
    void Folder(object s,RoutedEventArgs e)=>Open(Reports);
    async void Start(object s,RoutedEventArgs e)=>await Execute(false);
    async void BuildOnly(object s,RoutedEventArgs e)=>await Execute(true);
    void Stop(object s,RoutedEventArgs e){cancel?.Cancel();State.Text="●  정리 중";End.IsEnabled=false;}

    async Task Execute(bool build)
    {
        if(cancel!=null)return;
        cancel=new CancellationTokenSource();
        var ct=cancel.Token;
        Settings.IsEnabled=Begin.IsEnabled=Rebuild.IsEnabled=false;
        End.IsEnabled=true;clock.Restart();Journal.Clear();
        Session.Text=Fps.Text=Memory.Text="—";Errors.Text=Rounds.Text="0";
        try{
            int mode=Mode.SelectedIndex;
            int count=1;
            if(mode<2&&(!int.TryParse(Cycles.Text,out count)||count<1||count>10000))throw new Exception("회차를 1~10000 사이로 지정하세요.");
            if(!int.TryParse(TimeoutBox.Text,out var seconds)||seconds<2||seconds>3600)throw new Exception("무응답 제한은 2~3600초입니다.");
            var c=new Config{Output=Reports,Cycles=count,Sessions=mode==1?0:1,StartupSeconds=180,SilenceSeconds=seconds,SessionSeconds=Math.Max(600,count*220+180),FailureLimit=3};
            string name="모의 테스트 · 의도한 오류 3건";
            if(mode==3){
                c.Game=Environment.ProcessPath!;
                c.Args=["--fixture","demo","error"];
            }else{
                string file=FileBox.Text.Trim().Trim('"'),engine=EngineBox.Text.Trim().Trim('"');
                if(!File.Exists(file))throw new Exception("프로젝트 또는 게임 실행 파일을 선택하세요.");
                file=Path.GetFullPath(file);name=Path.GetFileNameWithoutExtension(file);
                List<string> args=[];
                if(file.EndsWith(".uproject",StringComparison.OrdinalIgnoreCase)){
                    c.Game=Project.Editor(engine);
                    if(!File.Exists(c.Game))throw new Exception("엔진 폴더에서 UnrealEditor.exe를 찾을 수 없습니다.");
                    if(build||source!=file||builtEngine!=engine||!File.Exists(staged)||!Directory.Exists(Path.Combine(Path.GetDirectoryName(staged)!,"Binaries","Win64"))){
                        State.Text="●  사본 준비 중";
                        string up=await Task.Run(()=>Project.Prepare(file,Path.Combine(Project.Home,"Projects"),Log,ct),ct);
                        State.Text="●  빌드 중";
                        await Project.Build(up,engine,Log,ct);
                        staged=up;source=file;builtEngine=engine;Save();
                    }
                    Log("사용 중인 QA 사본  "+staged);
                    if(build){State.Text="●  빌드 성공";return;}
                    args.Add(staged);
                    args.Add("-game");
                }else if(file.EndsWith(".exe",StringComparison.OrdinalIgnoreCase)&&!file.Equals(Environment.ProcessPath,StringComparison.OrdinalIgnoreCase))c.Game=file;
                else throw new Exception("지원 대상은 .uproject 또는 게임 .exe입니다.");
                args.AddRange(["-windowed","-ResX=1280","-ResY=720","-nosound"]);
                if(mode==2)args.Add("-QASmoke");
                c.Args=args.ToArray();
                if(mode<2)c.Plan=Plan.Text.Trim();
            }
            ct.ThrowIfCancellationRequested();
            State.Text=mode==3?"●  모의 실행 중":"●  테스트 중";
            var run=new MonitorRun{Log=Log,Report=p=>Dispatcher.InvokeAsync(()=>{report=p;View.IsEnabled=true;Save();Log(p);}),
                Update=(n,cycles,issues,fps,mb)=>Dispatcher.InvokeAsync(()=>{
                    Session.Text=n.ToString();Rounds.Text=cycles.ToString();Errors.Text=issues.ToString();
                    Fps.Text=mb>0?fps.ToString("F1"):"—";Memory.Text=mb>0?mb.ToString("N0"):"—";
                })};
            int result=await Task.Run(()=>run.Execute(c,name,ct),ct);
            State.Text=result==130?"●  중지됨":mode==3?"●  모의 실행 완료":result==0?"●  통과":"●  이슈 확인";
            Log(State.Text+"  ·  리포트에서 세부 내역을 확인하세요.");
        }
        catch(OperationCanceledException){State.Text="●  중지됨";}
        catch(Exception ex){State.Text="●  실행 실패";Log(ex.Message);}
        finally{
            clock.Stop();cancel.Dispose();cancel=null;
            Settings.IsEnabled=Begin.IsEnabled=true;End.IsEnabled=false;RefreshMode();Save();
            if(closing)_=Dispatcher.InvokeAsync(Close);
        }
    }

    internal async Task Probe()
    {
        FileBox.Text="ExampleGame.uproject"; Mode.SelectedIndex=3;
        await Execute(false);
        await Dispatcher.Yield(DispatcherPriority.ApplicationIdle);
        if(!View.IsEnabled || !File.Exists(report) || Errors.Text!="3")throw new Exception(Journal.Text);
        var root=(FrameworkElement)Content;
        Journal.Text=Journal.Text.Replace(Project.Home,"Reports").Replace("Reports\\Reports","Reports");
        var bmp=new System.Windows.Media.Imaging.RenderTargetBitmap((int)root.ActualWidth,(int)root.ActualHeight,96,96,System.Windows.Media.PixelFormats.Pbgra32);
        bmp.Render(root);
        var png=new System.Windows.Media.Imaging.PngBitmapEncoder();
        png.Frames.Add(System.Windows.Media.Imaging.BitmapFrame.Create(bmp));
        using var output=File.Create(Path.Combine(Project.Home,"demo.png"));
        png.Save(output);
    }
}

