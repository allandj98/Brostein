#if STANDALONE_TEST
using System;
using System.Net;
using System.Net.Http;
using System.Threading;
using System.Threading.Tasks;
using System.Web.Script.Serialization;
using System.Collections.Generic;

// Linked only into the isolated Mock.exe. No HTTP transport is created.
sealed class FakeClaimHandler : HttpMessageHandler {
    static readonly HashSet<string> seen=new HashSet<string>();
    protected override async Task<HttpResponseMessage> SendAsync(HttpRequestMessage request,CancellationToken cancel){
        if(request.Method!=HttpMethod.Post || request.RequestUri.AbsoluteUri!="https://driv-allan.lovable.app/api/driv/claim" ||
           request.Headers.Authorization!=null || request.Content.Headers.ContentType.MediaType!="application/json")
            throw new InvalidOperationException();
        var json=new JavaScriptSerializer();
        var body=json.Deserialize<Dictionary<string,string>>(await request.Content.ReadAsStringAsync());
        string code=body["code"];
        if(body.Count!=1||code.Length!=16||!seen.Add(code))return new HttpResponseMessage(HttpStatusCode.Forbidden);
        await Task.Delay(80,cancel);
        char key=code[0];
        if(key=='X')return new HttpResponseMessage(HttpStatusCode.Forbidden);
        if(key=='Y')return new HttpResponseMessage((HttpStatusCode)429);
        var profile=key=='Z'?"../escape":new string(Char.ToLowerInvariant(key),64);
        return new HttpResponseMessage(HttpStatusCode.OK){
            Content=new StringContent(json.Serialize(new {profile,nickname="Lik rytter"}))
        };
    }
}
#endif
