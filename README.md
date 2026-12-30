# PascalABC.NET

The experimental [native C++ prototype](native/README.md) includes a typed Pascal
interpreter and a Qt editor with a default night theme and bilingual English/Russian
runtime diagnostics. Tcl/Tk is retained as a historical comparison prototype. The
[architecture plan](docs/native-architecture.md) describes its intended scope
(Russian). The existing .NET implementation remains the current application.

PascalABC.NET is a modern Pascal programming language and an integrated
development environment for Microsoft .NET. The repository currently supports
two compiler targets:

- the complete system for .NET Framework 4.0/4.7.2;
- the console compiler for .NET 10.

## Downloads

Try the [experimental ABC Native Qt release for Windows x64](https://github.com/informatik-shi/pascalabcnet_pro_edition/releases/tag/native-cpp-qt-dev.230).
Extract the [portable ZIP](https://github.com/informatik-shi/pascalabcnet_pro_edition/releases/download/native-cpp-qt-dev.230/ABC-Native-Qt-win-x64.zip)
and run `Launch.cmd`. Open `examples/graphabc-animation.pas` and press F9 to see a
planet in orbit. For static drawings, try `graphabc-window.pas` and
`graphabc-paths.pas` in the same folder. This C++ build supports a
[subset of PascalABC.NET](native/README.md) and runs without installing Qt or .NET.

The [GitHub Releases page](https://github.com/informatik-shi/pascalabcnet_pro_edition/releases)
contains ready-to-use builds. Download the
[Windows x64 portable ZIP](https://github.com/informatik-shi/pascalabcnet_pro_edition/releases/download/portable-2026-10-16.1/PascalABCNET-Portable-win-x64.zip)
for the IDE, both compilers, and browser notebooks. Extract it and run
`PascalABCNET.cmd` for the IDE or `PascalABCNotebook.cmd` for
notebooks. Installation is not required.
SPython supports read-only `open()` for text and binary files and the `struct`
module for unpacking binary data. File modes can come from variables, and
unpacked numbers support arithmetic without casts. `with open(...) as source`,
`try/except`, default function arguments, and basic `lambda` expressions are
also supported; see the
[build and usage notes](docs/build-portable-spython.md).
The current `portable` branch runs its supported NumPy and pandas operations
natively in SPython/.NET. Matplotlib rendering still uses the bundled Python
runtime. The linked ZIP contains these changes. To reproduce it, build the
archive with `scripts\build-portable.ps1` using the steps in the usage notes.

## Building on Windows

PascalABC.NET is developed with Visual Studio 2026. Install the .NET desktop
development tools and the .NET 10 SDK.

Before the first complete .NET Framework build, run `_RegisterHelixNUnit.bat` as
Administrator. It installs the required HelixToolkit and NUnit assemblies into
the GAC.

### .NET Framework version

```bat
_ReBuildDebug.bat
_ReBuildRelease.bat
```

Build the Release configuration, rebuild Pascal units, and run the complete
.NET Framework test suite (Administrator privileges are required):

```bat
_RebuildReleaseAndRunTests.bat
```

Build and test the complete system, then create the Windows installers:

```bat
_GenerateAllSetups.bat
```

The generated installers are written to the `Release` directory.

### Portable Windows package (IDE and both compilers)

On the build machine, install the .NET 10 SDK and the Windows Desktop runtime.
Build the self-contained ZIP with:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File scripts\build-portable.ps1
```

The output is `Release\PascalABCNET-Portable-win-x64.zip`. Extract it and run
`PascalABCNET.cmd` without administrator rights; the command-line launchers are
`pabcnetc.cmd` and `pabcnetc-net10.cmd`. The package contains the .NET 10
runtime and an app-local `PABCRtl.dll`, so it does not need a system-wide
PascalABC.NET installation or GAC registration. Windows still needs its
.NET Framework 4.7.2 or newer component for the IDE and classic compiler.
If the extracted folder is read-only, the IDE stores work and settings under
`%LOCALAPPDATA%\abc.pro\Work`. Startup errors are logged under
`%LOCALAPPDATA%\abc.pro\Logs`.

The prebuilt `bin\Lib\PABCRtl.dll` is included in this branch because the
Pascal RTL is a required app-local runtime dependency. `-SkipBuild` repackages
existing outputs after a full build.

The complete Windows build and SPython editor verification steps are in
[`docs/build-portable-spython.md`](docs/build-portable-spython.md).

### abc.pro installer without administrator rights

Build the current portable package first, then run
`scripts\build-abc-pro-installer.ps1`. The resulting `Release-abc-pro\abc.pro-Setup-<version>-win-x64.exe`
installs the IDE, compilers, SPython, and notebooks for the current Windows user
in `%LOCALAPPDATA%\Programs\abc.pro`. See the
[reproducible installer instructions](docs/build-abc-pro-installer.md).

### Classroom server on a teacher computer

The abc.pro IDE can sign students in with a teacher-issued local IP address,
port, login, and password. A Flask server on the teacher's computer stores task
groups, task sets and tests, supplies a ZIP of Pascal assignments, verifies
submissions with the local .NET compiler from a Python virtual environment
(Docker is optional), and shows a live per-student summary. Teachers create
groups and assignments in the browser. See the
[Russian setup and build guide](docs/classroom.md).
The teacher server can be packaged separately with
`scripts\build-classroom-server.ps1` as `Release-classroom\abc-pro-classroom-local-win-x64.zip`.
For the local server, follow the [Docker-free deployment guide](docs/classroom-no-docker.md).

The portable package also includes a separate browser notebook. Run
`PascalABCNotebook.cmd` to create PascalABC.NET or SPython notebooks and show
graphics inline below code cells. See the [notebook guide](docs/notebook.md)
for usage, supported graphics modules, and reproducible build steps.

### .NET 10 console compiler

Build the console compiler and rebuild its standard units:

```bat
_RebuildStandartModules_net10.bat Release
```

Run the console test suites independently:

```bat
_RunCrossTargetTests_net472.bat
_RunCrossTargetTests_net10_clean.bat
```

Create the ready-to-publish .NET 10 console distribution:

```bat
_BuildConsoleNet10Distribution.bat
```

The resulting archive is written to
`Release\PascalABCNET-Console-net10.zip`.

## Linux and Mono

The existing Linux IDE and .NET Framework compiler run on Mono. A short source-build
command is:

```bash
git clone https://github.com/pascalabcnet/pascalabcnet
cd pascalabcnet
sh _RebuildReleaseAndRunTests.sh
```

Run the command-line compiler with:

```bash
cd bin
mono pabcnetc.exe
```

The complete installation guide, including distribution-specific Mono setup,
CP1251 support, and Mono registry configuration, is currently available in
Russian: [Installing PascalABC.NET on Linux](https://pascalabcnet.github.io/mydoc_linux1.html).

---

# PascalABC.NET: сборка проекта

PascalABC.NET — современный язык программирования Паскаль и интегрированная
среда разработки для платформы Microsoft .NET.

Репозиторий поддерживает две цели:

- полную систему для .NET Framework 4.0/4.7.2;
- консольный компилятор для .NET 10.

## Сборка в Windows

Разработка ведётся в Visual Studio 2026. Необходимо установить средства
разработки классических приложений .NET и .NET 10 SDK.

Перед первой полной сборкой версии для .NET Framework запустите `_RegisterHelixNUnit.bat` с правами
администратора. Сценарий устанавливает необходимые сборки HelixToolkit и NUnit
в GAC.

### Версия для .NET Framework

```bat
_ReBuildDebug.bat
_ReBuildRelease.bat
```

Сборка Release, перекомпиляция Pascal-модулей и полный прогон старых тестов
(требуются права администратора):

```bat
_RebuildReleaseAndRunTests.bat
```

Полная сборка, тестирование и создание Windows-установщиков:

```bat
_GenerateAllSetups.bat
```

Готовые установщики сохраняются в каталоге `Release`.

### Консольный компилятор .NET 10

Сборка компилятора и перекомпиляция стандартных модулей:

```bat
_RebuildStandartModules_net10.bat Release
```

Раздельный запуск консольных тестов:

```bat
_RunCrossTargetTests_net472.bat
_RunCrossTargetTests_net10_clean.bat
```

Создание готового дистрибутива консольного компилятора .NET 10:

```bat
_BuildConsoleNet10Distribution.bat
```

Результат сохраняется в
`Release\PascalABCNET-Console-net10.zip`.

## Linux и Mono

Существующая Linux IDE и legacy-компилятор работают под Mono. Полная актуальная
инструкция по установке Mono, поддержке кодировки CP1251 и настройке Mono
находится в документе
[«Установка PascalABC.NET под Linux»](https://pascalabcnet.github.io/mydoc_linux1.html).

Сборка исходного проекта и запуск тестов:

```bash
git clone https://github.com/pascalabcnet/pascalabcnet
cd pascalabcnet
sh _RebuildReleaseAndRunTests.sh
```

Запуск компилятора из командной строки:

```bash
cd bin
mono pabcnetc.exe
```

## Тесты

Основной набор тестов находится в каталоге `TestSuite`. Полный старый TestRunner
используется сценариями сборки .NET Framework. Для независимой проверки консольных
компиляторов используйте `_RunCrossTargetTests_net472.bat` и
`_RunCrossTargetTests_net10_clean.bat`.

## Тетрадки

В portable-сборку входит отдельное приложение `PascalABCNotebook.cmd`.
Оно запускает локальный сервер, открывает браузер, позволяет выбрать
PascalABC.NET или SPython и показывает графику прямо под ячейками.
Запуск, список графических модулей, воспроизводимая сборка и проверка
описаны в [руководстве по тетрадкам](docs/notebook.md).
Готовый архив доступен на [странице релиза](https://github.com/informatik-shi/pascalabcnet_pro_edition/releases/tag/portable-2026-10-08.2).

## Установка abc.pro без прав администратора

Для сборки установщика `abc.pro` сначала создайте актуальный portable-пакет,
затем запустите `scripts\build-abc-pro-installer.ps1`. Готовый файл появится в
`Release-abc-pro`. Он устанавливает IDE, компиляторы, SPython и тетрадки в
профиль текущего пользователя. Порядок сборки, установки и проверки описан в
[инструкции по установщику](docs/build-abc-pro-installer.md).

## Класс с сервером в локальной сети

Преподаватель запускает сервер Flask на своём компьютере и выдаёт ученикам его
IP-адрес, порт, логин и пароль. IDE скачивает архив заданий, проверяет открытые
тесты локально и отправляет решение на дополнительную изолированную проверку.
Сводная таблица учеников обновляется после каждого результата. Команды для
установки, создания групп, задач и тестов приведены в
[инструкции для класса](docs/classroom.md).
