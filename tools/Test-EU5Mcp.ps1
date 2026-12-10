param()
$ErrorActionPreference='Stop'
$workspace=[IO.Path]::GetFullPath((Split-Path -Parent $PSScriptRoot))
$paths=@('tools/mcp_eu5/winpipe.py','tools/mcp_eu5/bridge.py','tools/mcp_eu5/server.py','tools/mcp_eu5/client.py','tools/mcp_eu5/test_mcp.py','tools/Test-EU5Mcp.ps1')
$sources=@($paths|ForEach-Object{$path=Join-Path $workspace $_;[pscustomobject]@{Path=$path;Hash=(Get-FileHash -LiteralPath $path).Hash}})
$attempt=Join-Path $workspace ('build/mcp-tests-20261112/'+[DateTime]::UtcNow.ToString('HHmmss-fffffff'))
[void][IO.Directory]::CreateDirectory($attempt)
$python=(Get-Command python -CommandType Application -ErrorAction Stop).Source
Push-Location (Join-Path $workspace 'tools/mcp_eu5')
try{$output=@(& $python '-B' '-m' 'unittest' 'test_mcp' '-v' 2>&1);$code=$LASTEXITCODE}finally{Pop-Location}
$text=$output -join [Environment]::NewLine;$log=Join-Path $attempt 'tests.txt';[IO.File]::WriteAllText($log,$text+[Environment]::NewLine)
if($code -ne 0 -or $text -notmatch 'Ran 28 tests' -or $text -notmatch '(?m)^OK\s*$'){throw ('MCP_TESTS_FAILED '+$log+' '+$text)}
foreach($source in $sources){if((Get-FileHash -LiteralPath $source.Path).Hash -cne $source.Hash){throw 'MCP_SOURCES_CHANGED'}}
$receipt=[ordered]@{Kind='EU5McpDB67ProfilesTests';Schema=1;CreatedUtc=[DateTime]::UtcNow.ToString('o');Tests=28;Passed=$true;Sources=$sources;Log=$log;LogHash=(Get-FileHash -LiteralPath $log).Hash;GameStarted=$false;GameContacted=$false;Installed=$false}
$receiptPath=Join-Path $workspace 'build/reports/mcp-db67-tests-20261112.json'
[IO.File]::WriteAllText($receiptPath,($receipt|ConvertTo-Json -Depth 5)+[Environment]::NewLine,[Text.UTF8Encoding]::new($false))
[pscustomobject]@{Result='MCP_28_TESTS_PASS';Receipt=$receiptPath;GameContacted=$false}|ConvertTo-Json
