# Security Policy

## Scope
Dataviz is a local C++/Qt statistical visualization application. Relevant reports include unsafe CSV or project-file parsing, path traversal, memory-safety defects, command execution, unsafe SVG/export handling, dependency vulnerabilities and unintended disclosure through generated files or diagnostics.

## Reporting
Use GitHub's **Report a vulnerability** feature for private reports when available. Do not attach private datasets, credentials, customer information or malicious files to a public issue. If private reporting is unavailable, open a minimal issue requesting a private contact route.

Include the affected commit, operating system, compiler/Qt version, impact and a minimal sanitized reproduction. Allow time for investigation before public disclosure.

## Data handling
Use synthetic or authorized datasets for reproduction. Treat imported files and generated exports as untrusted content. A local desktop application is not automatically safe from malicious input files.
