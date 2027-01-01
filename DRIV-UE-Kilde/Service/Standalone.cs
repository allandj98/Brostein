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
    // Endpoint generated from settings/site.json by scripts/site-urls.mjs.
    const string ClaimUrl="https://driv-allan.lovable.app/api/driv/claim";
    // Fixed storage identifier shared with DrivCloud.cs, independent of DNS.
    const string ProfileScope="DRIV/Windows/v1/https://driv-allan.lovable.app/api/driv/claim";
    static readonly byte[] Purpose=Encoding.UTF8.GetBytes(ProfileScope);
    bool guest;
    string localName="";
    string Remembered {get{return Path.Combine(profileHome,"profile.dat");}}
    string Guests {get{return Path.Combine(profileHome,"Guests");}}
    // A Windows-only user has a random profile folder, independent of any
    // website identity. Never resolve a web account by matching a display name.
    sealed class PasswordProfile {
        public string username {get;set;}
        public string profile {get;set;}
        public string salt {get;set;}
        public string verifier {get;set;}
        public double kg {get;set;}
        public int cm {get;set;}
    }
    PasswordProfile passwordProfile;
    void LoadPasswordProfile(){
        string path=Path.Combine(profileHome,"local-user.dat");
        string pending=Path.Combine(profileHome,"..","Temp","DRIV-local-user-v1.dat");
        bool install=!testing && !File.Exists(path) && File.Exists(pending);
        string source=install?pending:path;
        if(!File.Exists(source))return;
        try{
            MakeFolder(profileHome);
            NoLink(source);
            if(new FileInfo(source).Length>8192)throw new InvalidDataException();
            byte[] sealedData=File.ReadAllBytes(source);
            byte[] bytes=ProtectedData.Unprotect(sealedData,dutf.GetBytes("DRIV/local-user/v1"),DataProtectionScope.CurrentUser);
            var account=new JavaScriptSerializer{MaxJsonLength=4096,RecursionLimit=4}.Deserialize<PasswordProfile>(dutf.GetString(bytes));
            if(account==null || !Regex.IsMatch(account.username??"",@"\A[\p{L}0-9_.-]{1,32}\z") ||
               !Regex.IsMatch(account.profile??"",@"\A[a-f0-9]{64}\z") ||
               Convert.FromBase64String(account.salt).Length!=16 || Convert.FromBase64String(account.verifier).Length!=32 ||
               !(account.kg>=35 && account.kg<=200) || account.cm<135 || account.cm>225)throw new InvalidDataException();
            // Only a validated, Windows-protected file may be installed.
            // File.Move refuses to overwrite an existing user's account.
            if(install)File.Move(pending,path);
            passwordProfile=account;
        }catch(Exception){Error("Kunne ikke lese den lokale brukeren. Start Brostein på nytt.");}
    }
    Identity VerifyPassword(string packet,out bool keep){
        keep=false;
        byte[] clear=null;
        try{
            if(passwordProfile==null || packet.Length>4096)throw new InvalidDataException();
            clear=ProtectedData.Unprotect(Convert.FromBase64String(packet),null,DataProtectionScope.CurrentUser);
            string[] fields=dutf.GetString(clear).Split('\n');
            if(fields.Length!=3 || fields[1].Length<1 || fields[1].Length>128 ||
               (fields[2]!="0" && fields[2]!="1"))throw new InvalidDataException();
            var user=passwordProfile;
            byte[] expected=Convert.FromBase64String(user.verifier);
            byte[] actual;
            using(var kdf=new Rfc2898DeriveBytes(fields[1],Convert.FromBase64String(user.salt),600000,HashAlgorithmName.SHA256))
                actual=kdf.GetBytes(expected.Length);
            int mismatch=0;
            for(int i=0;i<expected.Length;i++)mismatch|=actual[i]^expected[i];
            Array.Clear(actual,0,actual.Length);
            if(mismatch!=0 || !string.Equals(fields[0].Trim(),user.username,StringComparison.OrdinalIgnoreCase))
                throw new InvalidDataException();
            keep=fields[2]=="1";
            return new Identity{profile=user.profile,nickname=user.username};
        }catch(Exception){throw new InvalidDataException("Feil brukernavn eller passord.");}
        finally{if(clear!=null)Array.Clear(clear,0,clear.Length);}
    }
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
        catch(Exception){throw new InvalidOperationException("Kunne ikke koble til Brostein. Prøv igjen eller fortsett som gjest.");}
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
        // A first local login in the launcher and one in the hub must use
        // the same rider defaults. Never replace an existing rider's data.
        if(!guest && passwordProfile!=null && id.profile==passwordProfile.profile &&
           !File.Exists(Path.Combine(dir,"rytter.txt"))){
            rider.Kg=passwordProfile.kg;
            rider.Kit[8]=passwordProfile.cm;
            Save();
        }
    }
    void RestoreLocalProfile(){
        // Only a guest can be selected by the launch flag. A profile launch
        // must pass the same Windows-protected session check as a direct boot.
        string mode=Environment.GetEnvironmentVariable("DRIV_LAUNCH_MODE");
        if(mode=="guest"){
            try{
                LockProfiles();
                OpenLocalProfile(null,false);
            }catch(Exception ex){ReleaseLocalProfile();Error(ex.Message);}
            return;
        }
        if(!File.Exists(Remembered))return;
        try{
            LockProfiles();
            try{
                if(new FileInfo(Remembered).Length>16384)throw new InvalidDataException();
                string value=File.ReadAllText(Remembered,dutf);
                byte[] plain=ProtectedData.Unprotect(Convert.FromBase64String(value),Purpose,DataProtectionScope.CurrentUser);
                OpenLocalProfile(Verified(dutf.GetString(plain)),true);
            }catch(Exception){
                if(mode!="profile")File.Delete(Remembered);
                throw new InvalidDataException("Kunne ikke åpne lagret profil. Bruk en ny kode.");
            }
        }catch(Exception ex){ReleaseLocalProfile();Error(ex.Message);}
    }
    async Task StartLocalProfile(string action,string value){
        if(action=="remember"){remember=value=="1"||value=="true";return;}
        if(action!="login"&&action!="localLogin"&&action!="guest")throw new InvalidOperationException("Velg gjest eller logg inn først.");
        try{
            LockProfiles();
            if(action=="guest"){
                if(value.Length!=0)throw new InvalidDataException("Ugyldig gjestekommando.");
                OpenLocalProfile(null,false);
            }else{
                Identity id;
                bool keep;
                if(action=="localLogin"){
                    id=VerifyPassword(value,out keep);
                }else{
                    string[] fields=value.Split('|');
                    if(fields.Length!=2||(fields[1]!="1"&&fields[1]!="0"))
                        throw new InvalidDataException("Bruk en ny kode fra kontosiden.");
                    id=await ClaimCode(fields[0]);
                    keep=fields[1]=="1";
                }
                File.Delete(Remembered);
                OpenLocalProfile(id,keep);
                if(remember){
                    byte[] encrypted=ProtectedData.Protect(dutf.GetBytes(json.Serialize(id)),Purpose,DataProtectionScope.CurrentUser);
                    WriteDiaryFile(Remembered,Convert.ToBase64String(encrypted));
                }
            }
        }catch{ReleaseLocalProfile();throw;}
    }
    void LogoutLocal(){
        try{
            if(!guest)File.Delete(Remembered);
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
        ratesAuthorized=false;segmentMs=0;
        manualWatts=250;DrivSensor.GradePercent=100;DrivSensor.GradeStatus=DrivSensor.Problem="";
        RideBars.ResetGear();
        ResetExtras();
        if(profileLease!=null){profileLease.Dispose();profileLease=null;}
    }
    // Windows can briefly keep the incoming command locked during a move.
    // Retry the file operation only. Never dispatch the same action twice.
    T CommandFileAccess<T>(Func<T> operation){
        for(int retry=0;;retry++){
            try{NoLink(cmdFile);return operation();}
            catch(IOException ex){
                int code=ex.HResult&65535;
                if(retry>=8 || (code!=32 && code!=33))throw;
                System.Threading.Thread.Sleep(10);
            }
        }
    }
    void ClearCommand(){if(File.Exists(cmdFile))CommandFileAccess(()=>{File.Delete(cmdFile);return true;});}
    async Task ProcessLocalCommand(){
        try{
            // The hub waits for the file to disappear as an acknowledgement.
            // Keep an empty file while awaiting the server, never the code.
            string body;
            using(var file=CommandFileAccess(()=>new FileStream(cmdFile,FileMode.Open,FileAccess.ReadWrite,FileShare.None))){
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
