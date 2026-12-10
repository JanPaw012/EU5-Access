# Own small files only. Import exactly the two pure file helpers from the
# installer AST; do not execute the installer, its guards, or any game/start code.
[CmdletBinding(PositionalBinding=$false)]param()
$ErrorActionPreference='Stop'
$projectDirectory=Split-Path -Parent $PSScriptRoot
$installer=Join-Path $PSScriptRoot 'Install-EU5PresetKeyboardSurface-20261019.ps1'
$tokens=$null;$parseErrors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile($installer,[ref]$tokens,[ref]$parseErrors)
if($parseErrors.Count){throw 'REPLACE_FIXTURE_INSTALLER_AST_FAILED'}
$definitions=@{}
foreach($statement in $ast.EndBlock.Statements) {
 if($statement -is [Management.Automation.Language.FunctionDefinitionAst] -and
    $statement.Name -in @('FileHash','ReplaceOwnedFile')) {
  if($definitions.ContainsKey($statement.Name)){throw 'REPLACE_FIXTURE_DUPLICATE_HELPER'}
  $definitions[$statement.Name]=$statement.Extent.Text
 }
}
if($definitions.Count -ne 2){throw 'REPLACE_FIXTURE_MISSING_HELPER'}
. ([ScriptBlock]::Create($definitions.FileHash+"`n"+$definitions.ReplaceOwnedFile))
$fixtureDirectory=Join-Path $projectDirectory ('build\tests\preset-keyboard-replace-20261019-'+[Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $fixtureDirectory -ErrorAction Stop | Out-Null
$utf8=[Text.UTF8Encoding]::new($false)
$checks=0
function Check([bool]$condition,[string]$label) {
 ++$script:checks
 if(-not $condition){throw ('REPLACE_FIXTURE_FAILED_'+$label)}
}
foreach($name in @('Core','manifest')) {
 $destination=Join-Path $fixtureDirectory ($name+'.current')
 $original=Join-Path $fixtureDirectory ($name+'.original')
 $staged=Join-Path $fixtureDirectory ($name+'.install.staged')
 $displaced=Join-Path $fixtureDirectory ($name+'.install.displaced')
 [IO.File]::WriteAllText($destination,('old-'+$name+'-fixture'),$utf8)
 [IO.File]::Copy($destination,$original,$false)
 [IO.File]::WriteAllText($staged,('new-'+$name+'-fixture'),$utf8)
 $oldHash=FileHash $original;$newHash=FileHash $staged
 ReplaceOwnedFile $staged $destination $displaced $newHash $oldHash
 Check ((FileHash $destination) -eq $newHash -and (FileHash $displaced) -eq $oldHash -and
        -not (Test-Path -LiteralPath $staged)) ($name+'_install')
 $rollback=Join-Path $fixtureDirectory ($name+'.rollback.staged')
 $rollbackDisplaced=Join-Path $fixtureDirectory ($name+'.rollback.displaced')
 [IO.File]::Copy($original,$rollback,$false)
 ReplaceOwnedFile $rollback $destination $rollbackDisplaced $oldHash $newHash
 Check ((FileHash $destination) -eq $oldHash -and (FileHash $rollbackDisplaced) -eq $newHash -and
        (FileHash $original) -eq $oldHash -and -not (Test-Path -LiteralPath $rollback)) ($name+'_rollback')
}
# An unrecognized destination must remain untouched, with staged content and
# nonexistent displacement intact. This is not a fallback overwrite.
$unknown=Join-Path $fixtureDirectory 'unknown.current'
$unknownStage=Join-Path $fixtureDirectory 'unknown.staged'
$unknownDisplaced=Join-Path $fixtureDirectory 'unknown.displaced'
[IO.File]::WriteAllText($unknown,'unrecognized-fixture',$utf8)
[IO.File]::WriteAllText($unknownStage,'new-Core-fixture',$utf8)
$unknownHash=FileHash $unknown;$unknownStageHash=FileHash $unknownStage;$refused=$false
try {ReplaceOwnedFile $unknownStage $unknown $unknownDisplaced $unknownStageHash (FileHash (Join-Path $fixtureDirectory 'Core.original'))}
catch {
 if($_.Exception.Message -ne 'PRESET_KEYBOARD_REPLACE_UNRECOGNIZED_STATE'){throw}
 $refused=$true
}
Check ($refused -and (FileHash $unknown) -eq $unknownHash -and (FileHash $unknownStage) -eq $unknownStageHash -and
       -not (Test-Path -LiteralPath $unknownDisplaced)) 'unknown_refused_without_mutation'
foreach($mode in @('displaced','staged')) {
 $destination=Join-Path $fixtureDirectory ($mode+'.current')
 $staged=Join-Path $fixtureDirectory ($mode+'.staged')
 $displaced=Join-Path $fixtureDirectory ($mode+'.displaced')
 [IO.File]::WriteAllText($destination,'old-Core-fixture',$utf8)
 [IO.File]::WriteAllText($staged,('new-Core-fixture'+$(if($mode -eq 'staged'){'-mismatch'}else{''})),$utf8)
 if($mode -eq 'displaced'){[IO.File]::WriteAllText($displaced,'occupied-displacement-fixture',$utf8)}
 $oldHash=FileHash $destination;$stageHash=FileHash $staged
 $displacedHash=if($mode -eq 'displaced'){FileHash $displaced}else{''}
 $refused=$false
 try {ReplaceOwnedFile $staged $destination $displaced (FileHash (Join-Path $fixtureDirectory 'Core.rollback.displaced')) $oldHash}
 catch {
  if($_.Exception.Message -ne 'PRESET_KEYBOARD_REPLACE_UNRECOGNIZED_STATE'){throw}
  $refused=$true
 }
 $displacementIntact=if($mode -eq 'displaced'){(FileHash $displaced) -eq $displacedHash}else{-not (Test-Path -LiteralPath $displaced)}
 Check ($refused -and (FileHash $destination) -eq $oldHash -and (FileHash $staged) -eq $stageHash -and
        $displacementIntact) ($mode+'_refused_without_mutation')
}
[pscustomobject]@{Checks=$checks;Failures=0;FixtureDirectory=$fixtureDirectory;InstallerExecuted=$false;GameAccess=$false;GameStarts=0} | ConvertTo-Json
