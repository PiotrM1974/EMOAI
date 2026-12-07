param([string]$EspressifRoot = 'C:/Espressif', [string]$ProjectDirectory = $PSScriptRoot)
$ErrorActionPreference = 'Stop'
$tools = Join-Path $EspressifRoot 'tools'
$env:IDF_PATH = Join-Path $EspressifRoot 'v5.5.2/esp-idf'
$env:IDF_TOOLS_PATH = $EspressifRoot
$env:IDF_PYTHON_ENV_PATH = "$tools/python/v5.5.2/venv"
$env:ESP_ROM_ELF_DIR = "$tools/esp-rom-elfs/20241011"
$env:PYTHONUTF8 = '1'
$env:PYTHONDONTWRITEBYTECODE = '1'
$env:PATH = "$tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin;$tools/python/v5.5.2/venv/Scripts;$tools/cmake/3.30.2/bin;$tools/ninja/1.12.1;$env:PATH"
$env:IDF_COMPONENT_MANAGER = '1'
& "$tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin/riscv32-esp-elf-g++.exe" -std=c++17 -fsyntax-only "$ProjectDirectory/main/interaction_test.cpp" "$ProjectDirectory/main/runtime_policy_test.cpp" "$ProjectDirectory/main/pcm_base64_test.cpp" "$ProjectDirectory/main/sensory_test.cpp"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin/riscv32-esp-elf-g++.exe" -std=c++17 -fsyntax-only "$ProjectDirectory/main/wifi_retry_test.cpp"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
Write-Output 'Interaction compile-time tests: PASS'
& "$tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin/riscv32-esp-elf-g++.exe" -std=c++17 -fsyntax-only "$ProjectDirectory/main/news_parser_test.cpp"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin/riscv32-esp-elf-g++.exe" -std=c++17 -fsyntax-only "$ProjectDirectory/main/response_policy_test.cpp"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$tools/cmake/3.30.2/bin/cmake.exe" -S $ProjectDirectory -B "$ProjectDirectory/build-native" -G Ninja '-DIDF_TARGET=esp32c6' '-DPYTHON_DEPS_CHECKED=1' "-DPYTHON=$env:IDF_PYTHON_ENV_PATH/Scripts/python.exe"
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
& "$tools/cmake/3.30.2/bin/cmake.exe" --build "$ProjectDirectory/build-native"
exit $LASTEXITCODE
