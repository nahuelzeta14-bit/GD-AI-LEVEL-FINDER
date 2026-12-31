# GD AI Level Finder (prototype)

## 1. Backend (Node 20+, no dependencies)
PowerShell:

    cd backend
    $env:ANTHROPIC_API_KEY="your key"
    npm start

The key stays on the backend; the mod never sees it. It listens on 127.0.0.1 only.
For a phone or other players, deploy it behind HTTPS, set HOST=0.0.0.0 and ACCESS_TOKEN.
A token shipped to players is not secret, so also set a spending limit on the API key.

## 2. Mod
- Local: install Geode CLI and SDK 6.2.0, then `cd mod` and `geode build`.
- No toolchain: push this folder to GitHub; the Actions tab builds the .geode file.
- Change `id` and `developer` in mod/mod.json. Button: main menu, bottom bar.

## What is verified and what isn't
- Level IDs come only from AREDL or GDDL. Name, creator and difficulty come from the GD servers.
- Gameplay tags: AREDL (Extreme Demons only). "AI estimate" text is the model's opinion.
- Not yet tested: compiling, running in game, and live calls to AREDL, GDDL and the AI API.

## Test checklist
1. "Extreme demon with hard wave gameplay"
2. "Levels similar to Slaughterhouse", then More Like This
3. Medium filter + Underrated
4. Backend off: an error message should appear
5. Open and Copy ID
