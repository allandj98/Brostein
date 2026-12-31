"""Run the actual completion and badge methods with 64 synthetic, isolated profiles.

Use a real service state for the area and parent values. A small adapter supplies
the Slate container types. No installed game or saved rides are touched.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import os,json,subprocess,sys

qa=Path(__file__).resolve().parent
hub=qa.parent
root=qa.parents[3]
def body(file,start,end):
    text=file.read_text('utf-8-sig')
    a=text.index(start)
    return text[a:text.index(end,a)]
state=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root/'AlpsQA'/'state.json'
routes=[v for v in json.loads(state.read_bytes())['routes']if v['area']=='ventoux' and v['id'].startswith('fr-')]
assert len(routes)==6
expected={'fr-bedoin','fr-malaucene','fr-sault'}
assert {v['id'] for v in routes}==expected|{k+'-retour' for k in expected}
for r in routes:assert (r['parent']or r['id'])==r['id'].removesuffix('-retour')
check=body(root/'src'/'DRIV-Start'/'Data.cs','internal void Check(string dir)','internal static List<Course> Load')
cs='''
using System;
using System.IO;
using System.Linq;
using System.Text;
public class Completion {
    internal string Id;
    internal bool Done;
    internal bool IsFree=false;
''' +check+ '''
    static void Main(string[] args) {
        for(int mask=0;mask<64;mask++){
            string dir=Directory.CreateDirectory(mask.ToString()).FullName;
            for(int i=0;i<args.Length;i++){
                var c=new Completion(){Id=args[i]};
                var file=Path.Combine(dir,c.Id+"_");
                File.WriteAllText(file+"invalid.done","done");
                File.WriteAllText(file+"assisted.ready","ready");
                File.WriteAllText(file+"assisted.done","done");
                File.WriteAllText(file+"assisted.assisted","1");
                if ((mask&(1<<i))!=0)for(int day=1;day<=3;day++){
                    File.WriteAllText(file+day+".done","done");
                    File.WriteAllText(file+day+".ready","ready");
                }
                c.Check(dir);
                Console.Write(c.Done?'1':'0');
            }
            Console.WriteLine();
        }
    }
}'''
family=body(hub/'HubCatalogue.inl','static FString Family(','static FString CountryOf(')
badge=body(hub/'HubFilter.inl','int VentouxProgress()const','bool FitsTime(')
cpp='''
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#define TEXT(x) x
struct FString : std::string {
    using std::string::string;
    bool IsEmpty()const{return empty();}
};
struct CourseRow{
    FString id,parent,area;
    bool done=false;
    const CourseRow* AsObject()const{return this;}
};
using Obj=const CourseRow*;
FString Txt(Obj v,const std::string& k){return k=="id"?v->id:v->parent;}
FString AreaOf(Obj v){return v->area;}
FString RouteFamily(const FString& v){return v;}
bool Yes(Obj v,const std::string& k){return k=="done" && v->done;}
template<class T> struct TArray : std::vector<T> {
    void AddUnique(const T& v){if(std::find(this->begin(),this->end(),v)==this->end())this->push_back(v);}
    int Num()const{return int(this->size());}
};
const std::vector<Obj>& Items(const std::vector<Obj>& rows,const char*){return rows;}
''' +family+'''
struct Board{
    std::vector<Obj> Data;
''' +badge+'''
};
int main(){
    Board b;
    CourseRow rows[]={
''' + ''.join('{"%s","%s","%s"},'%(r['id'],r['parent']or '',r['area']) for r in routes)+'''
    {"fr-other","","paris",true},{"custom-fr-other","","ventoux",true}};
    for(auto& v:rows)b.Data.push_back(&v);
    std::string bits;
    while(std::cin>>bits){
        for(int j=0;j<6;j++)rows[j].done=bits.at(j)=='1';
        std::cout<<b.VentouxProgress()<<std::endl;
    }
}
'''
msvc=Path('C:/Program Files/Microsoft Visual Studio/2022/Community/VC/Tools/MSVC/14.44.35207')
sdk=Path('C:/Program Files (x86)/Windows Kits/10')
version='10.0.26100.0'
bin=msvc/'bin'/'Hostx64'/'x64'
with TemporaryDirectory(dir=qa) as d:
    temp=Path(d)
    env=dict(os.environ,TEMP=d,TMP=d,INCLUDE=';'.join(str(v) for v in [msvc/'include',sdk/'Include'/version/'ucrt']),
             LIB=';'.join(str(v) for v in [msvc/'lib'/'x64',sdk/'Lib'/version/'ucrt'/'x64',sdk/'Lib'/version/'um'/'x64']))
    def run(*cmd,data=''):
        p=subprocess.run(cmd,cwd=d,capture_output=True,input=data,env=env,text=True,errors='replace')
        if p.returncode:raise RuntimeError(p.stdout+p.stderr)
        return p.stdout
    (temp/'Completion.cs').write_text(cs,'utf-8-sig')
    (temp/'Badge.cpp').write_text(cpp,'utf8')
    run('C:/Windows/Microsoft.NET/Framework64/v4.0.30319/csc.exe','/nologo','/out:Completion.exe','Completion.cs')
    run(bin/'cl.exe','/nologo','/utf-8','/EHsc','/std:c++20','Badge.cpp')
    bits=run(temp/'Completion.exe',*[v['id'] for v in routes])
    assert bits.splitlines()==[f'{i:06b}'[::-1] for i in range(64)]
    result=[int(n) for n in run(temp/'Badge.exe',data=bits).splitlines()]
    counts=[len({r['id'].removesuffix('-retour')for r,on in zip(routes,flags) if on=='1'}) for flags in bits.splitlines()]
    assert result==counts and set(result)=={0,1,2,3}
    report={'state':state.parent.name,'ids':[r['id'] for r in routes],
            'profiles':dict(zip(bits.splitlines(),result)),'counts':{i:result.count(i) for i in range(4)}}
    (qa/'Ventoux48.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),'utf8')
    print('PASS',len(result),'isolated profiles, including assisted rides, repeat completions and return variants.',report['counts'])
