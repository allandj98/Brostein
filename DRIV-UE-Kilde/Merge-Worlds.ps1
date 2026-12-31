param(
    [Parameter(Mandatory)][string]$Module,
    [Parameter(Mandatory)][string]$Original
)
$ErrorActionPreference='Stop'

# The source projects remain independently buildable. Give their game modes,
# headers and externally linked types separate names in the combined module.
# Build-Hub supplies Update-RideSource and Set-ChangedSource.
function Add-DrivWorld([string]$World,[string]$Prefix) {
    $source=Join-Path (Split-Path $Original) "$World\Source\DrivOslo"
    $dest=Join-Path $Module $Prefix
    $null=[IO.Directory]::CreateDirectory($dest)
    $files=Get-ChildItem -LiteralPath $source -File | Where-Object {
        $_.Extension -in '.cpp','.h','.inl' -and $_.Name -ne 'DrivOslo.cpp'
    }
    $Shared=@('DrivHeadlamp.inl','LiveDraft5A.h','DrivAnatomy.h','DrivEffort.h','DrivCadence.h','DrivRoadBike.h','DrivOutfit.h','DrivOutfit.inl','DrivPersona.inl','DrivJacket.inl','DrivRiders.h','DrivLegs.inl','DrivWheelDetail.inl')
    if($World -eq 'DRIV-Kongsveien'){
        $files=@($files | Where-Object {$_.Name -notin $Shared})
        foreach($item in $Shared){$files+=Get-Item "$Original/Source/DrivOslo/$item"}
    }
    $includes=@{'DrivGameMode.generated.h'=$true}
    $parts=@{}
    $types=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach($file in $files){
        $includes[$file.Name]=$true
        $s=[IO.File]::ReadAllText($file.FullName)
        $s=Update-RideSource $file.Name $s $World
        $parts[$file.Name]=$s
        # Includes non-Driv names such as FAutumn, FBatch and FRoad.
        foreach($m in [regex]::Matches($s,'(?m)^struct[ \t]+(F[A-Z]\w*)\b')){
            $null=$types.Add($m.Groups[1].Value)
        }
    }
    if(!$parts.ContainsKey('DrivGameMode.h')){throw "No game mode found for $World"}

    # Consume comments and quoted values intact. Command line keys, material
    # asset paths and serialized strings must match the standalone projects.
    $tokens=[regex]::new(@'
(?mx)
    (?<include> \# [\t ]* include [\t ]* " (?<file>[^"\r\n]+) " )
  | (?<literal> //[^\r\n]* | /\*[\s\S]*?\*/ | "(?:\\.|[^"\\])*" | '(?:\\.|[^'\\])*' )
  | (?<data> \bFPaths::ProjectContentDir\(\) (?=\s*[/,]\s*TEXT\("DrivData(?:/|")) )
  | \b (?<symbol> ADriv\w+ | FDriv\w+ | __TYPES__ | Driv[A-Z]\w* | BuildDriv\w+ ) \b
'@.Replace('__TYPES__',($types -join '|')))
    $rewrite=[Text.RegularExpressions.MatchEvaluator]{
        param($match)
        $v=$match.Value
        if($match.Groups['include'].Success){
            $name=$match.Groups['file'].Value
            if($includes.ContainsKey($name)){return $v.Replace($name,$Prefix+$name)}
        }elseif($match.Groups['data'].Success){
            return '('+$v+' / TEXT("Rides/'+$World+'/"))'
        }elseif($match.Groups['symbol'].Success -and $v -cne 'DrivHub'){
            if($v[0] -cin 'A','F'){return $v.Substring(0,1)+$Prefix+$v.Substring(1)}
            return $Prefix+$v
        }
        return $v
    }
    foreach($file in $files){
        if($file.Name -eq 'DrivGameMode.h'){
            Assert-SourceCount $file.FullName $parts[$file.Name] '#include "DrivGameMode.generated.h"'
            Assert-SourceCount $file.FullName $parts[$file.Name] 'class DRIVOSLO_API ADrivGameMode :'
        }
        $s=$tokens.Replace($parts[$file.Name],$rewrite)
        if($file.Name -eq 'DrivGameMode.h'){
            Assert-SourceCount $file.FullName $s "#include `"${Prefix}DrivGameMode.generated.h`""
            Assert-SourceCount $file.FullName $s "class DRIVOSLO_API A${Prefix}DrivGameMode :"
        }
        if($s.Contains('DrivHub::') -and !$s.Contains('#include "DrivHub.h"')){
            # Preserve the first include for IWYU, and keep *.generated.h last.
            $first=[regex]::Match($s,'(?m)^#include[ \t]+["<][^\n]*\n')
            if($first.Success -and !$first.Value.Contains('.generated.h')){
                $pos=$first.Index+$first.Length
            }else{$pos=0}
            $s=$s.Insert($pos,'#include "DrivHub.h"'+[Environment]::NewLine)
        }
        Set-ChangedSource (Join-Path $dest ($Prefix+$file.Name)) $s
    }
}
Add-DrivWorld 'DRIV-Kongsveien' 'Kong'
# Fictional worlds are archived outside the Norway build.
