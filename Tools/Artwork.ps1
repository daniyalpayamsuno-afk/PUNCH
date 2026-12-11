$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
Set-Location (Join-Path $PSScriptRoot '..')
$dir=New-Item -ItemType Directory -Force Assets
function brush($c){[Drawing.SolidBrush]::new([Drawing.ColorTranslator]::FromHtml($c))}
function pen($c,$n){[Drawing.Pen]::new([Drawing.ColorTranslator]::FromHtml($c),$n)}
function poly($color,$pts){$g.FillPolygon((brush $color),[Drawing.PointF[]]$pts)}
function pt($x,$y){[Drawing.PointF]::new($x,$y)}
function canvas($w,$h){$script:b=[Drawing.Bitmap]::new([int]($w*$s),[int]($h*$s));$script:g=[Drawing.Graphics]::FromImage($b);$g.ScaleTransform($s,$s);$g.SmoothingMode='AntiAlias'}
function save($name){$b.Save((Join-Path $dir "$name@$($s)x.png"));$g.Dispose();$b.Dispose()}
foreach($s in 5,3){
canvas 768 480
$g.Clear([Drawing.Color]::FromArgb(166,169,170))
poly '#e1e2e2' @((pt 412 65),(pt 764 65),(pt 570 275),(pt 410 308))
poly '#98999a' @((pt 764 65),(pt 764 296),(pt 322 471))
poly '#c7c7c8' @((pt 764 300),(pt 764 470),(pt 496 470))
poly '#aa492d' @((pt 4 63),(pt 419 63),(pt 276 474),(pt 4 474))
$r=[Random]::new(214)
$g.SmoothingMode='None'
$ink=@((pen '#974026' 0.26),(pen '#ca6743' 0.24),(pen '#ad5030' 0.32))
for($i=0;$i -lt 100000;$i++){ $y=65+$r.NextDouble()*406;$x=5+$r.NextDouble()*(410-($y-65)*0.345);$g.DrawLine($ink[$i%3],[single]$x,[single]$y,[single]($x+$r.NextDouble()*2-1),[single]($y+$r.NextDouble()*2-1))}
$grain=[Drawing.Pen]::new([Drawing.Color]::FromArgb(28,255,255,255),0.17)
for($i=0;$i -lt 48000;$i++){$y=66+$r.NextDouble()*404;$min=420-($y-66)*0.345;$x=$min+$r.NextDouble()*(761-$min);$g.DrawLine($grain,[single]$x,[single]$y,[single]($x+4),[single]($y-3))}
$g.SmoothingMode='AntiAlias'
$g.FillRectangle((brush '#ceccca'),5,6,758,58)
$g.DrawRectangle((pen '#393838' 3),3,3,762,474)
$g.DrawRectangle((pen '#eeeae5' 1),6,6,756,468)
save 'panel'
canvas 224 224
$g.FillEllipse((brush '#4a423d'),5,7,215,215)
$g.FillEllipse((brush '#bdbab6'),5,3,214,214)
for($i=0;$i -lt 240;$i++){$a=$i*[Math]::PI/120;$g.DrawLine($grain,[single](112+104*[math]::Cos($a)),[single](110+104*[math]::Sin($a)),[single](112+107*[math]::Cos($a)),[single](110+107*[math]::Sin($a)))}
$p=[Drawing.Drawing2D.GraphicsPath]::new();$p.AddEllipse(10,8,204,204);$g.SetClip($p)
for($i=0;$i -lt 1440;$i++){$a=$i*[Math]::PI/720;$v=[int](164+38*[Math]::Cos(3*$a+0.7)+15*[Math]::Cos(5*$a));$col=[Drawing.Color]::FromArgb($v+4,$v+2,$v);$q=[Drawing.Pen]::new($col,0.65);$g.DrawLine($q,112,110,[single](112+105*[Math]::Cos($a)),[single](110+105*[Math]::Sin($a)));$q.Dispose()}
for($i=1;$i -lt 102;$i+=0.7){$g.DrawEllipse($grain,[single](112-$i),[single](110-$i),[single](2*$i),[single](2*$i))}
$g.ResetClip();$g.DrawEllipse((pen '#e4dfda' 1),10,8,204,204)
save 'cap'
}
