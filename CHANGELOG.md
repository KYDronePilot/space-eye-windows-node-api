# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic
Versioning](https://semver.org/spec/v2.0.0.html).

## [1.2.0] - 2026-12-25

### Added

- `StoreReview.RequestRateAndReview`, which shows the Microsoft Store's dialog
  for rating and reviewing the app, owned by a given window.

## [1.1.0] - 2026-12-23

### Added

- `StartupTask` API (`GetState`, `RequestEnable` and `Disable`) to control the
  startup task of a packaged app, such as a Windows Store build.

### Changed

- The addon builds with current versions of Node.js, node-gyp and Visual Studio
  (2022). The binary declares Node-API version 4.
- The workflow uses Node.js 26. It builds on every push to master and publishes
  only when a `v*` tag is pushed, through npm trusted publishing if the package
  has it set up.

### Fixed

- `GetMonitorDevicePathAt` and `GetWallpaper` free the string that Windows
  returns.
- `npm run build` passes the environment on to node-gyp, which needs it to find
  Visual Studio.

## [1.0.3] - 2020-12-25

### Added

- A project license and changelog

## [1.0.2] - 2020-12-25

### Added

- `wallpaper` tag to package.json.

### Changed

- Formatting in README

## [1.0.1] - 2020-12-25

### Added

- Keywords in package.json

## [1.0.0] - 2020-12-25

- Initial official release
