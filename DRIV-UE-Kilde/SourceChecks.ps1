# Literal, case-sensitive, non-overlapping matches, as in String.Replace.
function Assert-SourceCount([string]$Path,[string]$Body,[string]$Rule,[int]$Expected=1) {
    if (!$Rule) { throw "$Path - empty source rule" }
    $count=0
    $pos=0
    while (($pos=$Body.IndexOf($Rule,$pos,[StringComparison]::Ordinal)) -ge 0) {
        $count++
        $pos+=$Rule.Length
    }
    if ($count -ne $Expected) {
        throw "$Path - rule [$Rule] expected $Expected, found $count"
    }
}
