using System;
using System.IO;
using System.Linq;
using System.Net.Http;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading.Tasks;
using System.Web.Script.Serialization;

// The production service has one outbound operation. A one-use code chooses a
// local profile. Neither the returned identifier nor a remembered profile
// grants access to the website, and no journal data is sent.
partial class Driv {
    const string ClaimUrl="https://driv-allan.lovable.app/api/driv/claim";
    static readonly byte[] Purpose=Encoding.UTF8.GetBytes("DRIV/Windows/v1/"+ClaimUrl);
    bool guest;
    string localName="";
    string Remembered {get{return Path.Combine(profileHome,"profile.dat");}}
    string Guests {get{return Path.Combine(profileHome,"Guests");}}
    sealed class Identity {
        public string profile {get;set;}
        public string nickname {get;set;}
    }
    static Identity Verified(string body) {
        Identity id;
        try { id=new JavaScriptSerializer{MaxJsonLength=4096,RecursionLimit=4}.Deserialize<Identity>(body); }
        catch(Exception){id=null;}
        if(id==null||id.profile==null||!Regex.IsMatch(id.profile,@"\A[a-f0-9]{64}\z")||
           string.IsNullOrWhiteSpace(id.nickname)||id.nickname.Length>80||id.nickname.Any(Char.IsControl))
            throw new InvalidDataException("Ugyldig profilsvar. Prøv på nytt.");
        id.nickname=id.nickname.Trim();
        return id;
    }
    static async Task<Identity> ClaimCode(string input){
        string code=input.Trim().Replace("-","").Replace(" ","").ToUpperInvariant();
        if(!Regex.IsMatch(code,@"\A[A-HJ-NP-Z2-9]{16}\z"))
            throw new InvalidDataException("Skriv inn de 16 tegnene fra kontosiden.");
        try{
#if STANDALONE_TEST
            using(var http=new HttpClient(new FakeClaimHandler()))
#else
            using(var http=new HttpClient(new HttpClientHandler{AllowAutoRedirect=false,UseCookies=false,UseDefaultCredentials=false}))
#endif
            using(var data=new StringContent(new JavaScriptSerializer().Serialize(new{code}),Encoding.UTF8,"application/json")){
                http.Timeout=TimeSpan.FromSeconds(14);http.MaxResponseContentBufferSize=4096;
                http.DefaultRequestHeaders.CacheControl=new System.Net.Http.Headers.CacheControlHeaderValue{NoStore=true};
                using(var reply=await http.PostAsync(ClaimUrl,data)){
                    int status=(int)reply.StatusCode;
                    if(status==429)throw new InvalidDataException("For mange forsøk. Vent litt og prøv igjen.");
                    if(status==400||status==401||status==403)
                        throw new InvalidDataException("Koden er ugyldig eller utløpt. Hent en ny på kontosiden.");
                    if(status!=200)throw new HttpRequestException();
                    return Verified(await reply.Content.ReadAsStringAsync());
                }
            }
        }catch(InvalidDataException){throw;}
        catch(Exception){throw new InvalidOperationException("Kunne ikke koble til DRIV. Prøv igjen eller fortsett som gjest.");}
    }
    static void NoLink(string path){
        if((File.GetAttributes(path)&FileAttributes.ReparsePoint)!=0)
            throw new IOException("Uventet lenke i profilmappen.");
    }
    static void MakeFolder(string path){Directory.CreateDirectory(path);NoLink(path);}
    void LockProfiles(){
        MakeFolder(profileHome);
        ClaimProfile();
        if(File.Exists(Remembered))NoLink(Remembered);
        MakeFolder(Guests);
        // Only the holder of the global profile lock can own a guest session.
        // Any marked sessions left over after a power loss can now be removed.
        foreach(string path in Directory.EnumerateDirectories(Guests))DiscardGuest(path);
    }
    static void DeleteGuestFiles(string path){
        NoLink(path);
        foreach(string file in Directory.EnumerateFiles(path)){
            NoLink(file);if(Path.GetFileName(file)!=".driv-guest")File.Delete(file);
        }
        foreach(string child in Directory.EnumerateDirectories(path))DeleteGuestFiles(child);
        File.Delete(Path.Combine(path,".driv-guest"));
        Directory.Delete(path,false);
    }
    void DiscardGuest(string path){
        Guid id;
        if(string.IsNullOrEmpty(path)||Path.GetDirectoryName(path)!=Guests||
            !Guid.TryParseExact(Path.GetFileName(path),"N",out id))return;
        try{
            NoLink(Guests);NoLink(path);
            if(File.Exists(Path.Combine(path,".driv-guest")))DeleteGuestFiles(path);
        }catch(IOException){}catch(UnauthorizedAccessException){}
    }
    void OpenLocalProfile(Identity id,bool keep){
        guest=id==null;
        localName=guest?"Gjest":id.nickname;
        remember=!guest&&keep;
        if(guest){
            dir=Path.Combine(Guests,Guid.NewGuid().ToString("N"));
            MakeFolder(dir);
            File.WriteAllText(Path.Combine(dir,".driv-guest"),"1",dutf);
        }else{
            string profiles=Path.Combine(profileHome,"Profiles");
            MakeFolder(profiles);
            dir=Path.Combine(profiles,id.profile);
            MakeFolder(dir);
            foreach(string child in Directory.EnumerateFileSystemEntries(dir))NoLink(child);
        }
        Activate();
    }
    void RestoreLocalProfile(){
        if(!File.Exists(Remembered))return;
        try{
            LockProfiles();
            try{
                if(new FileInfo(Remembered).Length>16384)throw new InvalidDataException();
                string value=File.ReadAllText(Remembered,dutf);
                byte[] plain=ProtectedData.Unprotect(Convert.FromBase64String(value),Purpose,DataProtectionScope.CurrentUser);
                OpenLocalProfile(Verified(dutf.GetString(plain)),true);
            }catch(Exception){
                File.Delete(Remembered);
                throw new InvalidDataException("Kunne ikke åpne lagret profil. Bruk en ny kode.");
            }
        }catch(Exception ex){ReleaseLocalProfile();Error(ex.Message);}
    }
    async Task StartLocalProfile(string action,string value){
        if(action=="remember"){remember=value=="1"||value=="true";return;}
        if(action!="login"&&action!="guest")throw new InvalidOperationException("Velg gjest eller logg inn først.");
        try{
            LockProfiles();
            if(action=="guest"){
                if(value.Length!=0)throw new InvalidDataException("Ugyldig gjestekommando.");
                File.Delete(Remembered);
                OpenLocalProfile(null,false);
            }else{
                string[] fields=value.Split('|');
                if(fields.Length!=2||(fields[1]!="1"&&fields[1]!="0"))
                    throw new InvalidDataException("Bruk en ny kode fra kontosiden.");
                Identity id=await ClaimCode(fields[0]);
                File.Delete(Remembered);
                OpenLocalProfile(id,fields[1]=="1");
                if(remember){
                    byte[] encrypted=ProtectedData.Protect(dutf.GetBytes(json.Serialize(id)),Purpose,DataProtectionScope.CurrentUser);
                    WriteDiaryFile(Remembered,Convert.ToBase64String(encrypted));
                }
            }
        }catch{ReleaseLocalProfile();throw;}
    }
    void LogoutLocal(){
        try{
            File.Delete(Remembered);
            Save();
        }finally{
            try{DisconnectAll();}finally{ReleaseLocalProfile();}
        }
    }
    void ReleaseLocalProfile(){
        if(guest)DiscardGuest(dir);
        guest=loggedIn=remember=chosen=sensor=restartTrainer=false;
        finished=localName=lastRideGain=errorText=messageText="";
        dir=session=rideArgs=null;
        lastSwitch=preview=playing=probeRun=false;
        kit=null;career=null;rider=null;routes=null;selected=null;cache=null;
        manualWatts=250;DrivSensor.GradePercent=100;DrivSensor.GradeStatus=DrivSensor.Problem="";
        RideBars.ResetGear();
        ResetExtras();
        if(profileLease!=null){profileLease.Dispose();profileLease=null;}
    }
    void ClearCommand(){if(File.Exists(cmdFile)){NoLink(cmdFile);File.Delete(cmdFile);}}
    async Task ProcessLocalCommand(){
        try{
            // The hub waits for the file to disappear as an acknowledgement.
            // Keep an empty file while awaiting the server, never the code.
            NoLink(cmdFile);
            string body;
            using(var file=new FileStream(cmdFile,FileMode.Open,FileAccess.ReadWrite,FileShare.None)){
                try{
                    if(file.Length>64000)throw new InvalidDataException();
                    using(var reader=new StreamReader(file,dutf,true,4096,true))body=reader.ReadToEnd();
                }finally{file.SetLength(0);file.Flush(true);}
            }
            errorText=messageText="";
            Command command;
            try{command=json.Deserialize<Command>(body);}catch(Exception){command=null;}
            if(command==null||string.IsNullOrEmpty(command.action))Error("Ugyldig handling.");
            else{
                if(!Riding){finished="";lastSwitch=false;}
                try{await Execute(command.action,command.value??"");}
                catch(Exception ex){
                    Error(command.action=="login"&&!(ex is InvalidDataException||ex is InvalidOperationException)
                        ?"Innloggingen mislyktes. Bruk en ny kode.":ex.Message);
                }
            }
            Publish(true);
        }finally{ClearCommand();}
    }
}

// This build only uses built-in courses and their local history.
static class Rutepakker {
    internal static bool IsExtraRoute(string id){return false;}
}
