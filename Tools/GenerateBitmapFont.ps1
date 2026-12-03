param(
    [string]$FontPath = '',
    [string]$OutputPath = (Join-Path $PSScriptRoot '..\Resources\Image\UtaminYuki0Bold.png')
)

# ゲームのビルドや実行はしない。インストール済みの指定フォントからPNGだけを生成する。
# フォント本体はプロジェクトへコピーせず、出力画像だけをゲームで読み込む。
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

if ([string]::IsNullOrWhiteSpace($FontPath)) {
    $FontPath = Join-Path $env:LOCALAPPDATA 'Microsoft\Windows\Fonts\utamin=yuki0.otf'
    if (-not (Test-Path -LiteralPath $FontPath -PathType Leaf)) {
        $FontPath = Join-Path $env:WINDIR 'Fonts\utamin=yuki0.otf'
    }
    if (-not (Test-Path -LiteralPath $FontPath -PathType Leaf)) {
        # Fontsの画面上の名前と実体パスは異なる。別ユーザー配下の登録にも対応する。
        foreach ($registryPath in @('HKCU:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Fonts',
                                   'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Fonts')) {
            $registeredFonts = Get-ItemProperty -LiteralPath $registryPath -ErrorAction SilentlyContinue
            foreach ($property in $registeredFonts.PSObject.Properties) {
                if ($property.Name -like '*PtO*うたミン*ゆき0*' -and
                    (Test-Path -LiteralPath ([string]$property.Value) -PathType Leaf)) {
                    $FontPath = [string]$property.Value
                    break
                }
            }
            if (Test-Path -LiteralPath $FontPath -PathType Leaf) { break }
        }
    }
}
if (-not (Test-Path -LiteralPath $FontPath -PathType Leaf)) {
    throw 'PtO-うたミン-ゆき0 が見つかりません。-FontPath に実体ファイルを指定してください。'
}

$collection = [System.Drawing.Text.PrivateFontCollection]::new()
$bitmap = $null
$graphics = $null
$format = $null
$brush = $null
try {
    $collection.AddFontFile((Resolve-Path -LiteralPath $FontPath).Path)
    $family = $collection.Families[0]
    if ($family.Name -ne 'PtO-うたミン-ゆき0') {
        throw "指定フォントと異なります: $($family.Name)"
    }
    $style = [int][System.Drawing.FontStyle]::Bold
    $format = [System.Drawing.StringFormat]::GenericTypographic.Clone()
    $format.FormatFlags = $format.FormatFlags -bor [System.Drawing.StringFormatFlags]::MeasureTrailingSpaces
    $cellWidth = 32
    $cellHeight = 48
    $columns = 16
    $firstCharacter = 32
    $lastCharacter = 126
    $rows = [int][Math]::Ceiling(($lastCharacter - $firstCharacter + 1) / [double]$columns)

    function New-GlyphPath([int]$Code) {
        $glyphPath = [System.Drawing.Drawing2D.GraphicsPath]::new()
        if ($Code -eq [int][char]'%') {
            # このフォントに%は未収録。同じフォントの0と/を合わせて割合記号を作る。
            $glyphPath.AddString('/', $family, $style, 36.0, [System.Drawing.PointF]::Empty, $format)
            $glyphPath.AddString('0', $family, $style, 14.0, [System.Drawing.PointF]::new(0.0, 0.0), $format)
            $glyphPath.AddString('0', $family, $style, 14.0, [System.Drawing.PointF]::new(14.0, 20.0), $format)
        } else {
            $glyphPath.AddString([string][char]$Code, $family, $style, 36.0, [System.Drawing.PointF]::Empty, $format)
            if ($glyphPath.PointCount -eq 0) {
                # 未収録の記号を透明にしない。現在の画面で使わない記号も?で識別できる。
                $glyphPath.AddString('?', $family, $style, 36.0, [System.Drawing.PointF]::Empty, $format)
            }
        }
        return $glyphPath
    }

    # 全文字を同じ拡大率・基準線で配置する。gやyの下端もセル内へ収める。
    $minimumY = [single]::MaxValue
    $maximumY = [single]::MinValue
    for ($code = $firstCharacter + 1; $code -le $lastCharacter; ++$code) {
        $path = New-GlyphPath $code
        try {
            $bounds = $path.GetBounds()
            $minimumY = [Math]::Min($minimumY, $bounds.Top)
            $maximumY = [Math]::Max($maximumY, $bounds.Bottom)
        } finally {
            $path.Dispose()
        }
    }
    # Wの横幅で全字形を縮小すると数字まで小さくなる。高さは共通にし、横幅だけ個別に収める。
    $glyphScale = [single][Math]::Min(1.0, 42.0 / ($maximumY - $minimumY))
    $baselineOffset = [single](($cellHeight - ($maximumY - $minimumY) * $glyphScale) / 2.0 - $minimumY * $glyphScale)

    $bitmap = [System.Drawing.Bitmap]::new($columns * $cellWidth, $rows * $cellHeight,
        [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.Clear([System.Drawing.Color]::Transparent)
    $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
    # 白い字形だけを書き、実行時にBitmapFontの文字色を乗算する。縁取りは付けない。
    $brush = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::White)
    for ($code = $firstCharacter + 1; $code -le $lastCharacter; ++$code) {
        $index = $code - $firstCharacter
        $column = $index % $columns
        $row = [int][Math]::Floor($index / [double]$columns)
        $path = New-GlyphPath $code
        $matrix = [System.Drawing.Drawing2D.Matrix]::new()
        try {
            $bounds = $path.GetBounds()
            $horizontalScale = [single][Math]::Min($glyphScale, 28.0 / $bounds.Width)
            $offsetX = [single]($column * $cellWidth + ($cellWidth - $bounds.Width * $horizontalScale) / 2.0 - $bounds.X * $horizontalScale)
            $offsetY = [single]($row * $cellHeight + $baselineOffset)
            $matrix.Scale($horizontalScale, $glyphScale)
            $matrix.Translate($offsetX, $offsetY, [System.Drawing.Drawing2D.MatrixOrder]::Append)
            $path.Transform($matrix)
            $graphics.FillPath($brush, $path)
        } finally {
            $matrix.Dispose()
            $path.Dispose()
        }
    }
    $resolvedOutput = [System.IO.Path]::GetFullPath($OutputPath)
    [System.IO.Directory]::CreateDirectory([System.IO.Path]::GetDirectoryName($resolvedOutput)) | Out-Null
    $bitmap.Save($resolvedOutput, [System.Drawing.Imaging.ImageFormat]::Png)
    Write-Output "Generated: $resolvedOutput ($($bitmap.Width)x$($bitmap.Height), $($family.Name), Bold)"

    function Write-JapaneseLabel([string]$Text, [string]$FileName, [int]$Width, [switch]$AlignLeft) {
        $labelBitmap = [System.Drawing.Bitmap]::new($Width, 64, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        $labelGraphics = [System.Drawing.Graphics]::FromImage($labelBitmap)
        $labelPath = [System.Drawing.Drawing2D.GraphicsPath]::new()
        $labelMatrix = [System.Drawing.Drawing2D.Matrix]::new()
        $labelBrush = [System.Drawing.SolidBrush]::new([System.Drawing.Color]::Black)
        try {
            $labelGraphics.Clear([System.Drawing.Color]::Transparent)
            $labelGraphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
            $labelPath.AddString($Text, $family, $style, 54.0, [System.Drawing.PointF]::Empty, $format)
            $bounds = $labelPath.GetBounds()
            $scale = [single][Math]::Min(1.0, [Math]::Min(($Width - 8.0) / $bounds.Width, 56.0 / $bounds.Height))
            $labelMatrix.Scale($scale, $scale)
            $left = if ($AlignLeft) { 4.0 } else { ($Width - $bounds.Width * $scale) / 2.0 }
            $labelMatrix.Translate([single]($left - $bounds.X * $scale),
                [single]((64.0 - $bounds.Height * $scale) / 2.0 - $bounds.Y * $scale),
                [System.Drawing.Drawing2D.MatrixOrder]::Append)
            $labelPath.Transform($labelMatrix)
            $labelGraphics.FillPath($labelBrush, $labelPath)
            $labelOutput = Join-Path ([System.IO.Path]::GetDirectoryName($resolvedOutput)) $FileName
            $labelBitmap.Save($labelOutput, [System.Drawing.Imaging.ImageFormat]::Png)
            Write-Output "Generated: $labelOutput ($Text)"
        } finally {
            $labelBrush.Dispose()
            $labelMatrix.Dispose()
            $labelPath.Dispose()
            $labelGraphics.Dispose()
            $labelBitmap.Dispose()
        }
    }
    # Imageにある黒い日本語ラベルと同じフォント・太字・縁取りなしで、不足分だけ補う。
    Write-JapaneseLabel 'ボス' 'BossLabel.png' 128
    Write-JapaneseLabel 'キック' 'KickLabel.png' 192
    Write-JapaneseLabel 'Spaceキーでつぎへ (チュートリアル)' 'TitleStartGuide.png' 1408
    Write-JapaneseLabel 'Rキーでチュートリアルをスキップ' 'TitleSkipGuide.png' 1408
    Write-JapaneseLabel 'Spaceキーでほんばんへ / Rキーでれんしゅうをやりなおす' 'TutorialCompleteFooter.png' 2816 -AlignLeft
    Write-JapaneseLabel 'Rキーでリトライ / Spaceキーでタイトルへ' 'GameOverControls.png' 2112 -AlignLeft
} finally {
    if ($brush) { $brush.Dispose() }
    if ($graphics) { $graphics.Dispose() }
    if ($bitmap) { $bitmap.Dispose() }
    if ($format) { $format.Dispose() }
    $collection.Dispose()
}
