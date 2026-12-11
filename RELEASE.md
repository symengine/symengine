# Maintaining SymEngine

These notes are for SymEngine maintainers, and for AI coding agents working
on their behalf. They describe how a release is made.

## Making a release

Releases are tagged from `main` on `symengine/symengine` (remote `upstream`
in a typical checkout; `origin` is the maintainer's fork). Version numbers
follow `MAJOR.MINOR.PATCH` and tags are named `vX.Y.Z`.

### 1. Update AUTHORS

Run from the repository root:

```bash
bin/update_authors.sh
git diff AUTHORS
```

The script rebuilds `AUTHORS` from `git log` (keeping the 5-line header), so
new contributors are appended in order of their first commit.

- If a contributor shows up more than once (different emails, or a GitHub
  username instead of a real name), add a `.mailmap` entry mapping it to the
  canonical `Name <email>` and re-run the script.
- Commit message: `Add <first names> to AUTHORS. Welcome to SymEngine!!`
- Open a PR titled `Update AUTHORS` with this body (see #2210, #2216):

  ```markdown
  Adds the new contributors since the last update to `AUTHORS`.

  Welcome to SymEngine, and thank you for your contributions! @user1 @user2

  Here's how each of you will be listed. Please let us know if you'd like your name or email changed:

  | GitHub | AUTHORS entry |
  |---|---|
  | @user1 | Full Name <email> |
  ```

  If `.mailmap` was changed, say so in the first sentence. For contributors
  whose full name couldn't be found, add a line asking whether they would
  like to be listed by name. Find GitHub logins from the PRs they authored
  (`gh pr view <n> -R symengine/symengine --json author`).

### 2. Bump the version

Edit `SYMENGINE_MAJOR_VERSION` / `SYMENGINE_MINOR_VERSION` /
`SYMENGINE_PATCH_VERSION` near the top of `CMakeLists.txt`. That is the only
place the version is stored.

- Commit message: `Update version to X.Y.Z`
- PR titled `Update version to X.Y.Z`, body: ``Bumps the version in `CMakeLists.txt` to X.Y.Z.``
  (see #2211). The AUTHORS update may also go in the same PR (as in #2153).

### 3. Test with symengine.py

Before tagging, open a PR to `symengine/symengine.py` (branch `main`) that
moves it to the release, so its CI tests the exact commit that will be
tagged:

- `symengine_version.txt`: the full hash of the `symengine/symengine` `main`
  commit to be tagged (CI checks out whatever this file contains).
- `CMakeLists.txt`: `find_package(SymEngine X.Y.Z REQUIRED CONFIG ...)`.
- `README.md`: `SymEngine   >= X.Y.Z` in the prerequisites list.

Commit and PR title: `Update symengine to vX.Y.Z`. Fix any failures in
symengine (or symengine.py) before tagging. If `main` moves on before the
tag is made, update the hash.

### 4. Tag

After the AUTHORS and version PRs are merged and CI on `main` and in the
symengine.py PR is green, tag the tip of `main` (the commit in
symengine.py's `symengine_version.txt`). Tags are lightweight (not annotated):

```bash
git fetch upstream
git tag vX.Y.Z upstream/main
git push upstream vX.Y.Z
```

### 5. Source tarball

The release asset `symengine-X.Y.Z.tar.gz` is exactly a `git archive` of the
tag with a `symengine-X.Y.Z/` prefix:

```bash
git archive --format=tar.gz --prefix=symengine-X.Y.Z/ vX.Y.Z -o symengine-X.Y.Z.tar.gz
```

Upload it as an asset of the GitHub release for the tag (next step); that is
where the release tarball is distributed from.

### 6. GitHub release

Create a release named `vX.Y.Z` on the tag and upload the tarball:

```bash
gh release create vX.Y.Z symengine-X.Y.Z.tar.gz -R symengine/symengine \
    --title vX.Y.Z --notes-file notes.md
```

Release notes follow this layout (see the v0.15.0 release):

```markdown
## What's Changed

### Breaking Changes
* <PR title> by @author in https://github.com/symengine/symengine/pull/NNNN

### New Features
* ...

### Bug Fixes
* ...

## Contributors
* Full Name
* ...

**Full Changelog**: https://github.com/symengine/symengine/compare/vPREV...vX.Y.Z
```

Helpers for drafting the notes:

- `bin/release_notes.sh vPREV upstream/main` lists merged PR titles with
  their numbers.
- `bin/release_authors.sh vPREV upstream/main` lists the contributors to the
  release.

Sort each PR into Breaking Changes / New Features / Bug Fixes. Leave out
CI-only, formatting and AUTHORS/version-bump PRs. Bumps of minimum
dependency versions (CMake, LLVM, ...), changes to default build settings, and
any change to the signature of an existing function in the C wrapper
(`symengine/cwrapper.h`) go under Breaking Changes.

### Notes

- `bin/trigger_feedstock.sh` is a leftover from the Travis CI era and is not
  used any more.
