param([switch]$SelfTest)
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$zig = Join-Path $root 'build\tools\zig-x86_64-windows-0.14.1\zig.exe'
if (-not (Test-Path -LiteralPath $zig)) { throw 'Brak kompilatora Zig.' }
Push-Location $root
try {
    & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -Wno-dll-attribute-on-redeclaration -shared -o 'build\EU5AccessVersionPassive.dll' 'native\version_proxy_passive.c' -lkernel32
    if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano pasywnego proxy.' }
    & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -Wno-dll-attribute-on-redeclaration -DEU5_ACTIVE -shared -o 'build\EU5AccessVersionActive.dll' 'native\version_proxy_passive.c' -lkernel32
    if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano aktywnego proxy.' }
    & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -shared -o 'build\EU5AccessCore.dll' 'native\eu5access_inprocess.c' -lkernel32 -ladvapi32 -luser32
    if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano rdzenia w procesie EU5.' }
    if ($SelfTest) {
        & $zig cc -target x86_64-windows-gnu -municode -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessInProcessSelfTest.exe' 'native\version_proxy_passive_selftest.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu proxy.' }
        & (Join-Path $root 'build\EU5AccessInProcessSelfTest.exe') (Join-Path $root 'build\EU5AccessVersionPassive.dll')
        if ($LASTEXITCODE -ne 0) { throw 'Pasywne proxy nie przeszło testu eksportów.' }
        $proxyTest = Join-Path $root 'build\inprocess-proxy-test'
        New-Item -ItemType Directory -Path (Join-Path $proxyTest 'logs') -Force | Out-Null
        & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -shared -o (Join-Path $proxyTest 'EU5AccessCore.dll') 'native\inprocess_proxy_test_core.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano odizolowanego rdzenia testowego.' }
        Copy-Item -LiteralPath (Join-Path $root 'build\EU5AccessVersionActive.dll') -Destination (Join-Path $proxyTest 'EarlyStartProxy.dll') -Force
        & $zig cc -target x86_64-windows-gnu -municode -std=c11 -O2 -Wall -Wextra -Werror -o (Join-Path $proxyTest 'StartSelfTest.exe') 'native\inprocess_proxy_start_selftest.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu wczesnego startu.' }
        $marker = Join-Path $proxyTest ('marker-' + [DateTime]::UtcNow.Ticks + '.bin')
        & (Join-Path $proxyTest 'StartSelfTest.exe') (Join-Path $proxyTest 'EarlyStartProxy.dll') $marker (Join-Path $proxyTest 'logs') | Tee-Object -FilePath (Join-Path $root 'build\reports\inprocess-proxy-start-selftest.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Aktywne proxy nie przeszło odizolowanego testu startu.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessNavigationSelfTest.exe' 'native\inprocess_navigation_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu nawigacji.' }
        & (Join-Path $root 'build\EU5AccessNavigationSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\inprocess-navigation-selftest.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Nawigacja nie przeszła testu syntetycznego.' }
        & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessClipboardSelfTest.exe' 'native\clipboard_selftest.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu schowka.' }
        & (Join-Path $root 'build\EU5AccessClipboardSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\clipboard-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Kopiowanie do schowka nie przeszło testu.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessAchievementsSelfTest.exe' 'native\achievements_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu Osiągnięć.' }
        & (Join-Path $root 'build\EU5AccessAchievementsSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\achievements-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Osiągnięcia nie przeszły testu modeli i filtrów.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessCreateAccountSelfTest.exe' 'native\create_account_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu formularza konta.' }
        & (Join-Path $root 'build\EU5AccessCreateAccountSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\create-account-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Formularz konta nie przeszedł testu modeli i potwierdzenia.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessLoginSelfTest.exe' 'native\login_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu logowania.' }
        & (Join-Path $root 'build\EU5AccessLoginSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\login-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Logowanie nie przeszło testu tożsamości, prywatnych pól i faz SDK.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessMenuAccountSelfTest.exe' 'native\menu_account_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu konta w menu.' }
        & (Join-Path $root 'build\EU5AccessMenuAccountSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\menu-account-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Stany konta w menu nie przeszły testu.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessAccountMessageSelfTest.exe' 'native\account_message_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu komunikatu konta.' }
        & (Join-Path $root 'build\EU5AccessAccountMessageSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\account-message-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Komunikat konta nie przeszedł testu.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessSocialProfileSelfTest.exe' 'native\social_profile_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu formularza profilu.' }
        & (Join-Path $root 'build\EU5AccessSocialProfileSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\social-profile-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Formularz profilu nie przeszedł testu.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessSocialProfileBindingSelfTest.exe' 'native\social_profile_binding_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu powiązań przycisków profilu.' }
        & (Join-Path $root 'build\EU5AccessSocialProfileBindingSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\social-profile-binding-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Powiązania przycisków profilu nie przeszły testu.' }
        $settingsChecks = @(
            @('settings_selftest.c','EU5AccessSettingsSelfTest.exe'),
            @('settings_navigation_selftest.c','EU5AccessSettingsNavigationSelfTest.exe'),
            @('settings_binding_selftest.c','EU5AccessSettingsBindingSelfTest.exe')
        )
        foreach ($check in $settingsChecks) {
            & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o (Join-Path 'build' $check[1]) (Join-Path 'native' $check[0]) -lkernel32 -ladvapi32 -luser32
            if ($LASTEXITCODE -ne 0) { throw ('Nie zbudowano testu Ustawień: ' + $check[0]) }
            & (Join-Path $root (Join-Path 'build' $check[1])) | Tee-Object -FilePath (Join-Path $root (Join-Path 'build\reports' ($check[0] + '.20261003.txt')))
            if ($LASTEXITCODE -ne 0) { throw ('Ustawienia nie przeszły testu: ' + $check[0]) }
        }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -Wno-unused-function -o 'build\EU5AccessGuiRootSelfTest.exe' 'native\gui_root_discovery_test.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu korzeni GUI.' }
        & (Join-Path $root 'build\EU5AccessGuiRootSelfTest.exe')
        if ($LASTEXITCODE -ne 0) { throw 'Odkrywanie korzeni GUI nie przeszło testu.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessActivationSelfTest.exe' 'native\tester_activation_selftest.c' -lkernel32 -ladvapi32 -luser32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu żądań OK.' }
        & (Join-Path $root 'build\EU5AccessActivationSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\tester-activation-selftest-20261001.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Żądania OK nie przeszły testu.' }
        & $zig cc -target x86_64-windows-gnu -std=c11 -O2 -Wall -Wextra -Werror -o 'build\EU5AccessMenuPickerSelfTest.exe' 'native\menu_picker_selftest.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano testu kontroli zasłonięcia.' }
        & (Join-Path $root 'build\EU5AccessMenuPickerSelfTest.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\menu-picker-selftest-20261002.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Kontrola drzewa pickera nie przeszła testu.' }
        & $zig cc -target x86_64-windows-gnu -fms-extensions -std=c11 -O2 -Wall -Wextra -Werror -o 'build\ActivationSehCheck.exe' 'native\activation_seh_check.c' -lkernel32
        if ($LASTEXITCODE -ne 0) { throw 'Nie zbudowano kontroli wyjątku natywnego wywołania.' }
        & (Join-Path $root 'build\ActivationSehCheck.exe') | Tee-Object -FilePath (Join-Path $root 'build\reports\activation-seh-selftest-20261001.txt')
        if ($LASTEXITCODE -ne 0) { throw 'Nie potwierdzono przechwytywania wyjątku natywnego wywołania.' }
    }
    'Gotowe: proxy, rdzeń odczytu, aktywacja OK i przycisków menu. Instalacja gry bez zmian.'
} finally { Pop-Location }
