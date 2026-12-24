# Macht aus Restfarbe-Icon.png alle Groessen und die Restfarbe.ico
Add-Type -AssemblyName System.Drawing
$hier = $PSScriptRoot
$bild = New-Object System.Drawing.Bitmap (Join-Path $hier 'Restfarbe-Icon.png')
$teile = @()
foreach ($n in 16,20,24,32,40,48,64,128,256) {
    # klein: naeher ran, damit man den Stift noch erkennt
    $rand = if ($n -le 32) { 0.085 } elseif ($n -le 48) { 0.05 } else { 0.0 }
    $o = [single]($bild.Width * $rand); $w = [single]($bild.Width - 2 * $o)
    # erst in vierfacher Groesse mit runden Ecken, dann verkleinern: glatte Kanten
    $g4 = $n * 4; $gross = New-Object System.Drawing.Bitmap $g4, $g4
    $g = [System.Drawing.Graphics]::FromImage($gross); $g.SmoothingMode = 'AntiAlias'; $g.InterpolationMode = 'HighQualityBicubic'; $g.PixelOffsetMode = 'HighQuality'
    $voll = New-Object System.Drawing.Bitmap $g4, $g4; $h = [System.Drawing.Graphics]::FromImage($voll); $h.InterpolationMode = 'HighQualityBicubic'; $h.PixelOffsetMode = 'HighQuality'
    $attr = New-Object System.Drawing.Imaging.ImageAttributes; $attr.SetWrapMode('TileFlipXY')
    $h.DrawImage($bild, (New-Object System.Drawing.Rectangle 0,0,$g4,$g4), $o, $o, $w, $w, 'Pixel', $attr); $h.Dispose()
    $d = [single]($g4 * 0.36); $p = New-Object System.Drawing.Drawing2D.GraphicsPath
    $p.AddArc(0,0,$d,$d,180,90); $p.AddArc($g4-$d,0,$d,$d,270,90); $p.AddArc($g4-$d,$g4-$d,$d,$d,0,90); $p.AddArc(0,$g4-$d,$d,$d,90,90); $p.CloseFigure()
    $pinsel = New-Object System.Drawing.TextureBrush $voll; $g.FillPath($pinsel, $p); $g.Dispose()
    $klein = New-Object System.Drawing.Bitmap $n, $n; $k = [System.Drawing.Graphics]::FromImage($klein); $k.InterpolationMode = 'HighQualityBicubic'; $k.PixelOffsetMode = 'HighQuality'
    $k.DrawImage($gross, (New-Object System.Drawing.Rectangle 0,0,$n,$n), 0, 0, $g4, $g4, 'Pixel', $attr); $k.Dispose()
    $klein.Save((Join-Path $hier "Restfarbe-$n.png"), 'Png')
    $ms = New-Object System.IO.MemoryStream
    if ($n -eq 256) { $klein.Save($ms, 'Png') } else {
        $bw = New-Object System.IO.BinaryWriter $ms
        $bw.Write([int]40); $bw.Write([int]$n); $bw.Write([int]($n*2)); $bw.Write([int16]1); $bw.Write([int16]32); foreach ($i in 1..6) { $bw.Write([int]0) }
        for ($y = $n-1; $y -ge 0; $y--) { for ($x = 0; $x -lt $n; $x++) { $bw.Write([int]$klein.GetPixel($x,$y).ToArgb()) } }
        $bw.Write((New-Object byte[] ([int]([math]::Ceiling($n/32.0)*4*$n)))); $bw.Flush()
    }
    $teile += ,@($n, $ms.ToArray())
}
$aus = New-Object System.IO.BinaryWriter ([System.IO.File]::Create((Join-Path $hier 'Restfarbe.ico')))
$aus.Write([int16]0); $aus.Write([int16]1); $aus.Write([int16]$teile.Count); $ort = 6 + 16 * $teile.Count
foreach ($t in $teile) { $b = [byte]($t[0] % 256); $aus.Write($b); $aus.Write($b); $aus.Write([int16]0); $aus.Write([int16]1); $aus.Write([int16]32); $aus.Write([int]$t[1].Length); $aus.Write([int]$ort); $ort += $t[1].Length }
foreach ($t in $teile) { $aus.Write([byte[]]$t[1]) }
$aus.Close()
