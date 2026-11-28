# Third-party notices

Sound Switcher is distributed together with third-party components. The
original license texts are included in the `licenses` directory and in the
portable/installer distribution.

## Qt 6.7.2

The application uses unmodified Qt libraries dynamically linked as separate
DLL files.

- Copyright (C) The Qt Company Ltd. and contributors.
- License: GNU Lesser General Public License v3 (LGPLv3).
- Full license text: [licenses/LGPL-3.0.txt](licenses/LGPL-3.0.txt).
- Project website and source code: https://www.qt.io/
- Qt source code: https://download.qt.io/official_releases/qt/

The application source code is published in this repository. The Qt DLLs are
distributed unmodified and can be replaced with compatible builds of Qt, as
allowed by the LGPL.

Modules used: Qt Core, Gui, Widgets, Qml, Quick, Quick Controls 2,
Quick Layouts, Quick Dialogs, Quick Shapes, Network, Svg, OpenGL and their
transitive dependencies.

## Microsoft Visual C++ Runtime

The Windows distribution includes the Microsoft Visual C++ 2015-2022 x64
runtime DLLs (vcruntime140, msvcp140 and related files). Their use is governed
by the Microsoft Visual Studio license terms.

## Inno Setup

Inno Setup by Jordan Russell and Martijn Laan is used at build time to create
the Windows installer. Inno Setup itself is not part of the installed
application. https://jrsoftware.org/isinfo.php

## Build tools

CMake, Qt tooling, windeployqt, Inno Setup and the Visual Studio toolchain are
used only to build and package the project.
