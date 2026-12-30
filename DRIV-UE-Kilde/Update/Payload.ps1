# Share one allow-list between the offline installer and the HTTP release builder.
function Get-DrivPayload([string]$Folder) {
    foreach($entry in (Get-ChildItem -LiteralPath $Folder -Force)){
        if($entry.Attributes -band [IO.FileAttributes]::ReparsePoint -and $entry.LinkType){ throw "Links cannot be included: $entry" }
        if($entry.PSIsContainer){
            if($entry.Name -in 'Logs','Saved','Kontoer','QAData','Innlogging','Profil','Dagbok','Intermediate','Treningsdagbok','session','cache'){throw "Unexpected data folder: $entry"}
            Get-DrivPayload $entry.FullName
        } else {
            $seed=$entry.Directory.Name -eq 'Seed' -and $entry.Name -cmatch '^[a-f0-9]{64}$'
            if(!$entry.Length -or (!$seed -and $entry.Extension -notin '.exe','.dll','.bgra','.bin','.drv','.ini','.txt','.csv','.tsv','.json','.mjs','.cur','.pcm','.jpg','.wav','.pak','.ucas','.utoc','.md','.dmap','.sig') -or
                $entry.Name -in 'state.json','command.json','parent.pid','pending.txt','ports.txt','qa.local' -or
                $entry.Name -match '(^\.env|^karriere-|^profile\.|^session\.)'){throw "Unexpected file: $entry"}
            if($seed -and (Get-FileHash -LiteralPath $entry.FullName).Hash -ne $entry.Name){throw "Invalid seed object: $entry"}
            $entry
        }
    }
}
