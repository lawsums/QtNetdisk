# 支持的文件扩展名
$extensions = @(".cpp", ".py", ".c", ".java", ".go")

# 存储每种类型的总行数
$counts = @{}
$totalAll = 0

# 初始化计数器
foreach ($ext in $extensions) {
    $counts[$ext] = 0
}

# 获取当前目录及所有子目录下的匹配文件
$files = Get-ChildItem -File -Recurse | Where-Object { $extensions -contains $_.Extension }

if ($files.Count -eq 0) {
    Write-Host "No supported code files found in this directory and subdirectories." -ForegroundColor Yellow
    Pause
    exit
}

Write-Host "`nRecursive Code Line Count:`n" -ForegroundColor Green

foreach ($file in $files) {
    $content = Get-Content $file.FullName -ErrorAction SilentlyContinue
    $lineCount = $content.Count
    # 显示相对路径
    $relativePath = $file.FullName.Substring($PWD.Path.Length + 1)
    Write-Host "$relativePath : $lineCount lines" -ForegroundColor White

    $counts[$file.Extension] += $lineCount
    $totalAll += $lineCount
}

# 输出每种类型的统计
Write-Host "`nSummary by Language:" -ForegroundColor Green
foreach ($ext in $extensions) {
    $count = $counts[$ext]
    if ($count -gt 0) {
        Write-Host "$($ext.ToUpper().TrimStart('.')): $count lines" -ForegroundColor Cyan
    }
}

Write-Host "`nTotal lines (recursive): $totalAll" -ForegroundColor Magenta

# 暂停，等待按键
Pause