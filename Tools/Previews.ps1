$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
Set-Location (Join-Path $PSScriptRoot '..')
$qa=New-Item -ItemType Directory -Force QA
function color($c){[Drawing.ColorTranslator]::FromHtml($c)}
function fill($c){[Drawing.SolidBrush]::new((color $c))}
function label($t,$x,$y,$w,$h,$size,$c){$f=[Drawing.Font]::new('Arial',$size,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel);$fmt=[Drawing.StringFormat]::new();$fmt.Alignment='Center';$fmt.LineAlignment='Center';$g.DrawString($t,$f,(fill $c),[Drawing.RectangleF]::new($x,$y,$w,$h),$fmt);$f.Dispose();$fmt.Dispose()}
foreach($job in @(@(65,5,'master'),@(65,3,'runtime'),@(-100,1,'soften-max'),@(-50,1,'soften-half'),@(0,1,'neutral'),@(50,1,'enhance-half'),@(100,1,'enhance-max'),@(65,1,'default'),@(65,(640/768),'minimum'),@(65,(1600/768),'maximum'),@(65,1,'bypassed'))){
$v,$k,$name=$job
$b=[Drawing.Bitmap]::new([int](768*$k),[int](480*$k));$g=[Drawing.Graphics]::FromImage($b);$g.ScaleTransform($k,$k);$g.SmoothingMode='AntiAlias';$g.InterpolationMode='HighQualityBicubic'
foreach($layer in 'panel','cap'){$im=[Drawing.Image]::FromFile((Resolve-Path "Assets/$layer@5x.png"));if($layer -eq 'panel'){$g.DrawImage($im,0,0,768,480)}else{$g.DrawImage($im,272,136,224,224)};$im.Dispose()}
$a=$v*1.35
$g.DrawArc([Drawing.Pen]::new((color '#474440'),1),256,118,256,256,135,270)
if($v -ne 0){$g.DrawArc([Drawing.Pen]::new((color '#ffeece'),3),256,118,256,256,[single](-90+[math]::Min(0,$a)),[single][math]::Abs($a))}
foreach($i in -12..12){$t=$i*[math]::PI/16;$g.DrawLine([Drawing.Pen]::new((color '#383633'),1),[single](384+128*[math]::Sin($t)),[single](246-128*[math]::Cos($t)),[single](384+136*[math]::Sin($t)),[single](246-136*[math]::Cos($t)))}
$t=$a*[math]::PI/180;$g.DrawLine([Drawing.Pen]::new((color '#131313'),4),[single](384+46*[math]::Sin($t)),[single](246-46*[math]::Cos($t)),[single](384+98*[math]::Sin($t)),[single](246-98*[math]::Cos($t)))
label 'PUNCH' 26 10 140 46 30 '#171717';label 'D.A PRODUCTION' 178 20 141 30 13 '#161616';$g.FillRectangle((fill '#242321'),332,20,274,30);label '<     TIGHT DRUM ATTACK     >' 332 20 274 30 14 '#fff6e8'
if($name -eq 'bypassed'){$status='BYPASS ON'}else{$status='BYPASS OFF'};label $status 623 20 121 30 14 '#171717'
label 'PUNCH' 312 372 144 36 32 '#171717';label 'SOFTEN' 181 318 90 30 16 '#ffffff';label 'ENHANCE' 484 318 102 30 16 '#171717';$g.FillRectangle((fill '#272423'),341,414,86,30);label ($v.ToString('+0;-0;0')+'%') 341 414 86 30 18 '#fff6e8'
foreach($x in 30,565){$g.FillRectangle((fill '#211d1c'),$x,171,174,130);$title=if($x -eq 30){'BEFORE'}else{'AFTER'};label $title $x 174 174 25 14 '#fff6ed';$prev=[Drawing.PointF]::new($x+5,279);for($i=0;$i -lt 160;$i++){$d=$i-17;$amp=if($d -lt 0){0}else{45*[Math]::Exp(-$d/15)*(.72+.28*[Math]::Cos($d/2))};if($x -eq 565 -and $name -ne 'bypassed'){$amp*=1+$v/180*[Math]::Exp(-[Math]::Max(0,$d)/14)};$next=[Drawing.PointF]::new($x+5+$i,279-$amp);$g.DrawLine([Drawing.Pen]::new((color '#ffeecc'),1.3),$prev,$next);$prev=$next}}
$b.Save((Join-Path $qa "$name.png"));$g.Dispose();$b.Dispose()
}
