# StickyWidgetII
    
!['StickyWidgetII'](https://github.com/markcapella/StickyWidgetII/blob/main/screenshot.png)
    
## Description
    StickyWidgetII is an X-based App prototype for windows
    that act like KDE Plasmoids.
    
    Desktop widgets with various views can be stuck in place to
    the desktop below other windows and display custom views with
    a transparent visual background such as Clocks, Reminders,
    Lightstrands, Meters & more!
    
    Widget remembers workstation, position, size, settings etc.
    
    Cursor hover reveals SettingsButton that toggles widget in
    & out of "Desktop Stuck" state.
    
    When stuck to the desktop, widget ignores clicks & passes
    all mouse actions to desktop (input transparency), so it
    doesn't get in the way.
    
    While "Stuck" to the desktop, your Desktop Panel will not
    display an item for it in your Task manager, so it doesn't
    clutter it up.
    
    
## Installation.
    
### Install Pre-reqs.

For Debian systems:

    sudo apt install git cmake build-essential pkg-config qt6-base-dev libx11-dev libxft-dev libxfixes-dev libxext-dev libpng-dev

For Fedora systems:

    sudo dnf install git cmake gcc gcc-c++ make pkg-config qt6-devel libX11-devel libXft-devel libXfixes-devel libXext-devel libpng-devel

### Clone StickyWidgetII source folder.

    git clone https://github.com/markcapella/StickyWidgetII

### CD into source repo.

    cd StickyWidgetII


## Basic development.

    mkdir build
    cd build
    cmake ..

    make
    make run

    sudo make install
    sudo make uninstall
    
    make clean
    cd ..
    rm -rf build
    
    
## Usage after install.
    StickyWidgetII
    
    
## markjamescapella@proton.me Rocks !
    Yeah I do.
    
    
