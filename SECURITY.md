# Security policy

## Scope and safe use

The current `main/` dashboard is an HTTP service for a trusted local Wi-Fi network. It has no authentication or TLS, so it must not be exposed through router port forwarding or placed directly on the public internet. Unknown HTTP routes and methods are rejected, request lines are bounded, and Wi-Fi secrets are kept in ignored local files.

The earlier `HY_M302_WiFi_Dashboard/` sketch is an experimental prototype and has not received the same review as `main/`.

## Reporting a vulnerability

Please do not publish Wi-Fi credentials, tokens, or an exploitable security report in a public issue. For a GitHub-hosted copy, use **Security → Report a vulnerability** if private vulnerability reporting is enabled. Otherwise, contact the repository owner privately before sharing details.

## Before publishing

- Confirm `.env` and every generated `arduino_secrets.h` are ignored by Git.
- Review `git status --short` and the staged diff before committing.
- If a credential enters Git history, rotate it; deleting the visible file does not erase earlier commits.
- Enable GitHub secret scanning and push protection when the repository settings provide them.
