using System;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Media;
using System.Runtime.InteropServices;
using System.Speech.AudioFormat;
using System.Text;
using System.Threading.Tasks;
using Jon=Windows.Media.SpeechSynthesis.SpeechSynthesizer;
using Desktop=System.Speech.Synthesis.SpeechSynthesizer;

// Local, optional text-to-speech when UE has no recorded voice for a cue.
// The file only selects a fixed phrase. Never speak file contents or URLs.
static class Veistemme {
    static readonly string[] Lines={"Eyy jonge!","God tur!","Fantastisk vær vi har!","Stå på kompis!"};
    static readonly string[] Driver={"Get the","out of the road!"};
    const int Hz=22050;
    static string active;
    static long last=-1;
    static Task<byte[]> pending;
    static SoundPlayer playing;
    static DateTime release;

    static bool Decode(string text,out long seq,out int cue){
        seq=-1;cue=-1;
        string[] pair=text.Trim().Split('|');
        return pair.Length==2 && long.TryParse(pair[0],NumberStyles.None,CultureInfo.InvariantCulture,out seq) &&
            int.TryParse(pair[1],NumberStyles.AllowLeadingSign,CultureInfo.InvariantCulture,out cue) && cue>=-1 && cue<=4;
    }
    static string ReadCue(string path){
        try{
            if(!File.Exists(path))return "";
            using(var f=File.Open(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite|FileShare.Delete)){
                if(f.Length<3 || f.Length>96)return "";
                using(var reader=new StreamReader(f,Encoding.UTF8,true))return reader.ReadToEnd();
            }
        }catch(IOException){return "";}catch(UnauthorizedAccessException){return "";}
    }
    // Only the launcher dispatcher may publish or stop an utterance. Replacing
    // the task removes the only playback path for an obsolete or muted cue.
    internal static void Tick(string session){
        if(string.IsNullOrEmpty(session)){Stop();return;}
        if(session!=active){Stop();active=session;}
        long seq;int cue;
        if(Decode(ReadCue(session+".speak"),out seq,out cue) && seq!=last){
            last=seq;Cancel();
            if(cue>=0)pending=Task.Run(async delegate{
                try{return cue==4?BuildDriver():await Greeting(cue);}
                catch(Exception){return (byte[])null;} // absent language pack: UE still shows the caption
            });
        }
        if(playing!=null && DateTime.UtcNow>release)Cancel();
        if(pending==null || !pending.IsCompleted)return;
        var ready=pending;pending=null;
        try{
            byte[] wav=ready.GetAwaiter().GetResult();
            if(wav==null || wav.Length<45)return;
            playing=new SoundPlayer(new MemoryStream(wav,false));
            playing.Load();playing.Play(); // asynchronous, no changes to the system mixer
            release=DateTime.UtcNow.AddSeconds(8);
        }catch(Exception){Cancel();}
    }
    static void Cancel(){
        pending=null;
        var p=playing;playing=null;
        if(p==null)return;
        try{p.Stop();p.Stream.Dispose();p.Dispose();}catch(Exception){}
    }
    internal static void Stop(){Cancel();active=null;last=-1;}

    static async Task<byte[]> Greeting(int cue){
        var selected=Jon.AllVoices.Where(v=>v.Language.StartsWith("nb-",StringComparison.OrdinalIgnoreCase)
            || v.Language.StartsWith("nn-",StringComparison.OrdinalIgnoreCase)
            || v.Language.StartsWith("no-",StringComparison.OrdinalIgnoreCase))
            .OrderByDescending(v=>v.DisplayName.Contains("Jon")).FirstOrDefault();
        if(selected==null)return null;
        using(var speech=new Jon()){
            speech.Voice=selected;
            using(var sound=await speech.SynthesizeTextToStreamAsync(Lines[cue]))
            using(var input=sound.AsStreamForRead())
            using(var data=new MemoryStream()){
                input.CopyTo(data);
                return data.ToArray();
            }
        }
    }
    static byte[][] English(){
        using(var speech=new Desktop()){
            var v=speech.GetInstalledVoices().Where(a=>a.Enabled && a.VoiceInfo.Culture.TwoLetterISOLanguageName=="en")
                .OrderByDescending(a=>a.VoiceInfo.Name.Contains("Zira")).First();
            speech.SelectVoice(v.VoiceInfo.Name);
            var format=new SpeechAudioFormatInfo(Hz,AudioBitsPerSample.Sixteen,AudioChannel.Mono);
            var pcm=new byte[2][];
            for(int i=0;i<pcm.Length;i++)using(var output=new MemoryStream()){
                speech.SetOutputToAudioStream(output,format);
                speech.Speak(Driver[i]);
                speech.SetOutputToNull();
                pcm[i]=output.ToArray();
            }
            return pcm;
        }
    }
    // Some Windows profiles have a working SAPI voice but no default device
    // visible to System.Speech. Bind the same voice straight to SpMemoryStream.
    static void Release(object o){if(o!=null && Marshal.IsComObject(o))Marshal.FinalReleaseComObject(o);}
    static byte[][] EnglishMemory(){
        dynamic speech=null,voices=null,voice=null,format=null;
        try{
            speech=Activator.CreateInstance(Type.GetTypeFromProgID("SAPI.SpVoice",true));
            voices=speech.GetVoices("Language=409","Name=Microsoft Zira Desktop");
            voice=voices.Item(0);speech.Voice=voice;
            format=Activator.CreateInstance(Type.GetTypeFromProgID("SAPI.SpAudioFormat",true));
            format.Type=22; // SAFT22kHz16BitMono
            var pcm=new byte[2][];
            for(int i=0;i<pcm.Length;i++){
                dynamic data=Activator.CreateInstance(Type.GetTypeFromProgID("SAPI.SpMemoryStream",true));
                try{
                    data.Format=format;
                    speech.AllowAudioOutputFormatChangesOnNextSet=false;
                    speech.AudioOutputStream=data;
                    speech.Speak(Driver[i],0);
                    pcm[i]=(byte[])data.GetData();
                }finally{Release((object)data);}
            }
            return pcm;
        }finally{Release((object)speech);Release((object)voice);Release((object)voices);Release((object)format);}
    }
    static void Phrase(BinaryWriter writer,byte[] pcm){
        int start=0,end=pcm.Length-2;
        while(start<end && Math.Abs((int)BitConverter.ToInt16(pcm,start))<72)start+=2;
        while(end>start && Math.Abs((int)BitConverter.ToInt16(pcm,end))<72)end-=2;
        if(end<=start)throw new InvalidDataException("Tom talemelding.");
        // Remove the pause Windows inserts after every fragment. Preserve
        // a short margin around the first and last audible samples.
        start=Math.Max(0,start-2*(Hz/50));end=Math.Min(pcm.Length,end+2*(Hz/50));
        writer.Write(pcm,start,end-start);
    }
    static void Censor(BinaryWriter writer){
        int samples=(int)Math.Round(Hz*.35);
        for(int i=0;i<samples;i++){
            double fade=Math.Min(1,Math.Min(i,samples-1-i)/(.015*Hz));
            writer.Write((short)(1900*fade*Math.Sin(2*Math.PI*880*i/Hz)));
        }
    }
    static byte[] BuildDriver(){
        byte[][] parts;
        try{parts=English();}catch(Exception){parts=EnglishMemory();}
        using(var output=new MemoryStream())
        using(var writer=new BinaryWriter(output)){
            writer.Write(Encoding.ASCII.GetBytes("RIFF"));writer.Write(0);
            writer.Write(Encoding.ASCII.GetBytes("WAVEfmt "));writer.Write(16);
            writer.Write((short)1);writer.Write((short)1);writer.Write(Hz);writer.Write(2*Hz);
            writer.Write((short)2);writer.Write((short)16);
            writer.Write(Encoding.ASCII.GetBytes("data"));writer.Write(0);
            Phrase(writer,parts[0]);Censor(writer);Phrase(writer,parts[1]);
            int length=(int)output.Length;
            output.Position=4;writer.Write(length-8);output.Position=40;writer.Write(length-44);
            return output.ToArray();
        }
    }
    // Offline diagnostic only. No playback, volume changes or audio files.
    internal static string SelfTest(){
        long n;int id;
        if(!Decode("83|2\n",out n,out id) || n!=83 || id!=2 || !Decode("84|-1",out n,out id) ||
           id!=-1 || Decode("1|5",out n,out id) || Decode("0|1|2",out n,out id) || Decode("text",out n,out id))
            throw new InvalidDataException("Feil ved lesing av stemmesignal.");
        return Task.Run(async delegate{
            var status=new StringBuilder();
            for(int i=0;i<5;i++){
                var wave=i==4?BuildDriver():await Greeting(i);
                if(wave==null || wave.Length<4096 || Encoding.ASCII.GetString(wave,0,4)!="RIFF" ||
                   Encoding.ASCII.GetString(wave,8,4)!="WAVE" || BitConverter.ToInt16(wave,20)!=1 ||
                   BitConverter.ToInt32(wave,4)!=wave.Length-8)
                    throw new InvalidDataException("Mangler Windows-stemme for signal "+i);
                using(var memory=new MemoryStream(wave,false))
                using(var player=new SoundPlayer(memory))player.Load();
                status.AppendFormat("{0}={1}Hz/{2}B ",i,BitConverter.ToInt32(wave,24),wave.Length);
            }
            return status.ToString().Trim();
        }).GetAwaiter().GetResult();
    }
}
