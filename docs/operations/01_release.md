# Releasing

Releases are built by [`.github/workflows/release.yml`](../../.github/workflows/release.yml) when a `v*` tag is pushed. They contain zipped, ad-hoc signed VST3, AU and Standalone builds for Apple Silicon.

## Cutting a release

1. Bump `project(LexyII VERSION x.y.z)` in the root [`CMakeLists.txt`](../../CMakeLists.txt) and merge it to `main`.
2. Tag the merge commit and push the tag:

   ```sh
   git tag v0.1.0
   git push origin v0.1.0
   ```

3. The workflow builds, runs the tests, checks the tag matches the CMake version, and publishes a GitHub release with generated notes.

## Constraints & traps

- **The tag has to match the CMake version**, or the workflow fails before publishing.
- **Builds are not notarized.** macOS quarantines downloaded bundles. Clear it with `xattr -dr com.apple.quarantine "Lexy II.component"` (same for the VST3 and the app).
- **Every zip carries a `Licences` folder.** The GPL and AGPL require the licence text to travel with the binaries, so keep it when changing the packaging step.
- **Both workflows need Node.** CMake builds the web UI with npm (`npm ci` from `ui/package-lock.json`), so the workflows install the current LTS Node before configuring.
- **CI** ([`ci.yml`](../../.github/workflows/ci.yml)) builds and tests every push to `main` and every pull request, on the same runner image as releases.
