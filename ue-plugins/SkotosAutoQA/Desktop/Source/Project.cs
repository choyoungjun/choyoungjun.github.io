using System.IO;
using System.Diagnostics;
using System.IO.Compression;
using System.Reflection;
using System.Text.Json.Nodes;
using Microsoft.Win32;

static class Project
{
    public static string Home=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"SkotosAutoQADesktop");
    public static string Engine(string project)
    {
        var v="5.7";
        try{
            if(File.Exists(project)&&project.EndsWith(".uproject",StringComparison.OrdinalIgnoreCase))
                v=JsonNode.Parse(File.ReadAllText(project))?["EngineAssociation"]?.ToString()??v;
        }catch{}
        var list=new List<string>();
        foreach(var pair in new[]{(@"HKEY_CURRENT_USER\SOFTWARE\Epic Games\Unreal Engine\Builds",v),
            (@"HKEY_LOCAL_MACHINE\SOFTWARE\EpicGames\Unreal Engine\"+v,"InstalledDirectory")})
            try{if(Registry.GetValue(pair.Item1,pair.Item2,null) is string root)list.Add(root);}catch{}
        list.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"Epic Games","UE_"+v));
        foreach(var disk in DriveInfo.GetDrives().Where(x=>x.DriveType==DriveType.Fixed))
            foreach(var folder in new[]{"","Epic Games","Program Files/Epic Games"})
                list.Add(Path.Combine(disk.Name,folder,"UE_"+v));
        return list.Select(x=>Path.Combine(x,"Engine")).FirstOrDefault(x=>File.Exists(Editor(x)))??"";
    }
    public static string Editor(string engine)=>Path.Combine(engine,"Binaries","Win64","UnrealEditor.exe");
    public static string Prepare(string file,string parent,Action<string> log,CancellationToken token)
    {
        var root=Path.GetDirectoryName(file)!;
        var name=Path.GetFileNameWithoutExtension(file);
        var data=JsonNode.Parse(File.ReadAllText(file),null,new(){AllowTrailingCommas=true,CommentHandling=System.Text.Json.JsonCommentHandling.Skip})!.AsObject();
        if(!Directory.Exists(Path.Combine(root,"Source")))throw new Exception("C++ Source 폴더가 필요합니다. Blueprint 전용 프로젝트는 C++ 클래스를 먼저 추가하세요.");
        string target=Path.Combine(parent,name+"-"+DateTime.Now.ToString("yyyyMMdd-HHmmss")+"-"+Guid.NewGuid().ToString("N")[..5]);
        if(Path.GetFullPath(target).StartsWith(Path.GetFullPath(root).TrimEnd('\\')+"\\",StringComparison.OrdinalIgnoreCase))throw new Exception("사본 경로가 프로젝트 안에 있습니다. 다른 작업 폴더를 선택하세요.");
        Directory.CreateDirectory(target);
        log("QA 사본  "+target);
        int files=0;
        void Copy(string src,string dst)
        {
            token.ThrowIfCancellationRequested();
            if((File.GetAttributes(src)&FileAttributes.ReparsePoint)!=0)throw new IOException("링크 폴더는 사본을 만들 수 없습니다. "+src);
            Directory.CreateDirectory(dst);
            foreach(var path in Directory.EnumerateFiles(src)){
                token.ThrowIfCancellationRequested();
                File.Copy(path,Path.Combine(dst,Path.GetFileName(path)));
                if(++files%500==0)log($"{files:N0}개 파일 복사");
            }
            foreach(var path in Directory.EnumerateDirectories(src)){
                if(Path.GetFileName(path) is "Intermediate" or ".git" or ".vs" or "DerivedDataCache")continue;
                Copy(path,Path.Combine(dst,Path.GetFileName(path)));
            }
        }
        foreach(var part in new[]{"Config","Source","Content","Plugins","Build","Resources","Shaders"}){
            var src=Path.Combine(root,part);
            if(Directory.Exists(src))Copy(src,Path.Combine(target,part));
        }
        string prefix="Standard/";
        var existing=Path.Combine(target,"Plugins","SkotosAutoQA");
        if(Directory.Exists(existing))
            Directory.Move(existing,Path.Combine(target,"PreviousAutoQA"));
        using var zip=new ZipArchive(Assembly.GetExecutingAssembly().GetManifestResourceStream("SkotosAutoQA.Payload.zip")!);
        foreach(var entry in zip.Entries.Where(e=>e.FullName.StartsWith(prefix)&&e.Name.Length>0)){
            string dest=Path.Combine(target,entry.FullName[prefix.Length..]);
            Directory.CreateDirectory(Path.GetDirectoryName(dest)!);
            entry.ExtractToFile(dest);
        }
        if(!File.Exists(Path.Combine(existing,"SkotosAutoQA.uplugin")))throw new Exception("플러그인 설치 실패");
        data["Plugins"]??=new JsonArray();
        var plugins=data["Plugins"]!.AsArray();
        var qa=plugins.FirstOrDefault(i=>i?["Name"]?.ToString()=="SkotosAutoQA");
        if(qa==null)plugins.Add(new JsonObject{["Name"]="SkotosAutoQA",["Enabled"]=true});
        else qa["Enabled"]=true;

        var destFile=Path.Combine(target,Path.GetFileName(file));
        File.WriteAllText(destFile,data.ToJsonString());
        log("범용 Pawn"+" 플러그인 설치 완료");
        return destFile;
    }

    public static async Task Build(string up,string engine,Action<string> log,CancellationToken token)
    {
        var root=Path.GetDirectoryName(up)!;
        string[] targets=Directory.GetFiles(Path.Combine(root,"Source"),"*Editor.Target.cs",SearchOption.AllDirectories);
        var match=targets.FirstOrDefault(x=>Path.GetFileName(x)==Path.GetFileNameWithoutExtension(up)+"Editor.Target.cs")??targets.SingleOrDefault();
        if(match==null)throw new Exception("Source에서 Editor.Target.cs 파일을 찾을 수 없습니다.");
        var ubt=Path.Combine(engine,"Binaries","DotNET","UnrealBuildTool","UnrealBuildTool.dll");
        var host=Directory.EnumerateFiles(Path.Combine(engine,"Binaries","ThirdParty","DotNet"),"dotnet.exe",SearchOption.AllDirectories)
            .FirstOrDefault(x=>x.Contains("win-x64"))??"dotnet.exe";
        var info=new ProcessStartInfo(host){WorkingDirectory=root,CreateNoWindow=true,UseShellExecute=false,RedirectStandardOutput=true,RedirectStandardError=true};
        info.Environment["DOTNET_CLI_HOME"]=Home;
        foreach(var a in new[]{ubt,Path.GetFileName(match).Replace(".Target.cs",""),"Win64","Development","-Project="+up,"-Log="+Path.Combine(root,"AutoQA-build.log"),"-NoHotReloadFromIDE","-MaxParallelActions=4","-gather","-NoUBA"})info.ArgumentList.Add(a);
        token.ThrowIfCancellationRequested();
        using var proc=Process.Start(info)??throw new Exception("빌드 시작 실패");
        using var reg=token.Register(()=>{try{proc.Kill(true);}catch(InvalidOperationException){}});
        async Task Read(StreamReader stream){while(await stream.ReadLineAsync() is string line)log(line);}
        await Task.WhenAll(Read(proc.StandardOutput),Read(proc.StandardError),proc.WaitForExitAsync());
        token.ThrowIfCancellationRequested();
        if(proc.ExitCode!=0)throw new Exception("빌드 실패 · "+Path.Combine(root,"AutoQA-build.log"));
    }
}
