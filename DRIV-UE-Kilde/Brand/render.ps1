using namespace System.Windows
using namespace System.Windows.Media
using namespace System.Windows.Media.Imaging
$ErrorActionPreference='Stop'
Add-Type -AssemblyName PresentationCore,WindowsBase
Set-Location $PSScriptRoot
function Write-VectorGroup ($elem,$dc,$fill) {
    if($elem.HasAttribute('fill')){$fill=[SolidColorBrush]::new([ColorConverter]::ConvertFromString($elem.GetAttribute('fill')))}
    $depth=0
    foreach($t in [regex]::Matches($elem.GetAttribute('transform'),'([A-Za-z]+)\((.*?)\)')){
        $n=[double[]]($t.Groups[2].Value -split '[, ]+')
        switch($t.Groups[1].Value){
            'translate' {$dc.PushTransform([TranslateTransform]::new($n[0],$n[1]))}
            'scale' {$dc.PushTransform([ScaleTransform]::new($n[0],$(if($n.Count -gt 1){$n[1]}else{$n[0]})))}
            'skewX' {$dc.PushTransform([SkewTransform]::new($n[0],0))}
            default {throw "unknown $t"}
        }
        $depth++
    }
    if($elem.HasAttribute('clip-path')){
        $id=$elem.GetAttribute('clip-path').Substring(5).TrimEnd(')')
        $d=$svg.SelectSingleNode("//*[@id='$id']").FirstChild.GetAttribute("d")
        $dc.PushClip([Geometry]::Parse($d)); $depth++
    }
    if($elem.LocalName -eq 'path'){$dc.DrawGeometry($fill,$null,[Geometry]::Parse($elem.GetAttribute("d")))}
    foreach($c in $elem.ChildNodes){if($c.LocalName -in 'g','path'){Write-VectorGroup $c $dc $fill}}
    for($j=0;$j -lt $depth;$j++){$dc.Pop()}
}
foreach($name in 'tempo','stone','blokk'){
    [xml]$svg=Get-Content "$name.svg" -Encoding utf8 -Raw
    $root=$svg.DocumentElement
    $v=[double[]]($root.GetAttribute("viewBox") -split ' ')
    $bitmap=[RenderTargetBitmap]::new($v[2],$v[3],96,96,[PixelFormats]::Pbgra32)
    $vis=[DrawingVisual]::new()
    $dc=$vis.RenderOpen()
    $dc.PushTransform([TranslateTransform]::new(-$v[0],-$v[1]))
    Write-VectorGroup $root $dc ([Brushes]::Black)
    $dc.Pop();$dc.Close();$bitmap.Render($vis)
    $png=[PngBitmapEncoder]::new()
    $png.Frames.Add([BitmapFrame]::Create($bitmap))
    $out=[IO.File]::Create("$PSScriptRoot\$name.png")
    try{$png.Save($out)}finally{$out.Dispose()}
    $f=[FormatConvertedBitmap]::new($bitmap,[PixelFormats]::Bgra32,$null,0)
    $pixels=[byte[]]::new($v[2]*$v[3]*4);$f.CopyPixels($pixels,$v[2]*4,0)
    [IO.File]::WriteAllBytes("$PSScriptRoot\$name.bgra",$pixels)
    if($name -eq 'stone'){$stone=$bitmap}
}
$icons=@()
foreach($side in 16,24,32,48,64,128,256){
    $vis=[DrawingVisual]::new()
    $dc=$vis.RenderOpen()
    $dc.DrawRoundedRectangle([SolidColorBrush]::new([Color]::FromRgb(23,23,23)),$null,[Rect]::new(0,0,$side,$side),$side*.23,$side*.23)
    $dc.DrawImage($stone,[Rect]::new(.035*$side,.065*$side,.93*$side,.87*$side))
    $dc.Close()
    $b=[RenderTargetBitmap]::new($side,$side,96,96,[PixelFormats]::Pbgra32)
    $b.Render($vis)
    $png=[PngBitmapEncoder]::new();$png.Frames.Add([BitmapFrame]::Create($b))
    $out=[IO.MemoryStream]::new();$png.Save($out)
    $icons+=,@($side,$out.ToArray())
}
$wr=[IO.BinaryWriter]::new([IO.File]::Create("$PSScriptRoot\Brostein.ico"))
$wr.Write([uint16]0);$wr.Write([uint16]1);$wr.Write([uint16]$icons.Count)
$offset=6+16*$icons.Count
foreach($i in $icons){$wr.Write([byte]($i[0]%256));$wr.Write([byte]($i[0]%256));$wr.Write([uint16]0);$wr.Write([uint16]1);$wr.Write([uint16]32);$wr.Write([int]$i[1].Length);$wr.Write([int]$offset);$offset+=$i[1].Length}
foreach($i in $icons){$wr.Write([byte[]]$i[1])}
$wr.Close()