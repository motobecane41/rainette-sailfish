Name:       rainette
Summary:    Endless river crossing
Version:    1.0
Release:    3
License:    GPLv3+
Source0:    %{name}-%{version}.tar.bz2
BuildRequires:  pkgconfig(sdl2)
BuildRequires: pkgconfig(glesv2)
BuildRequires: gcc-c++
BuildRequires:  desktop-file-utils

%description
Guide a little frog across roads and streams to collect fireflies.

%prep
%setup -q -n %{name}-%{version}

%build
make clean
make %{?_smp_mflags} CFLAGS="%{optflags}"

%install
install -D -m 755 rainette %{buildroot}%{_bindir}/rainette
install -D -m 644 rainette.desktop %{buildroot}%{_datadir}/applications/rainette.desktop
for s in 86 108 128 172; do
  install -D -m 644 icons/${s}x${s}/rainette.png \
    %{buildroot}%{_datadir}/icons/hicolor/${s}x${s}/apps/rainette.png
done
desktop-file-install --delete-original \
  --dir %{buildroot}%{_datadir}/applications \
  %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/rainette
%{_datadir}/applications/rainette.desktop
%{_datadir}/icons/hicolor/*/apps/rainette.png
