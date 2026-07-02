# java-manager

A comprehensive C library for discovering, managing, and interacting with Java installations.

[![License](https://img.shields.io/badge/License-MIT%20OR%20Apache--2.0-blue.svg)](LICENSE-MIT.txt)

## Features

- **Cross‑platform** – Works on Windows, macOS, and Linux.
- **Java discovery** – Find Java via `PATH` (quick_search), Everything SDK on Windows (deep_search, requires `everything` feature), or multi‑strategy full scan (full_search):
  - **Windows**: Registry (HKLM + HKCU, including Azul, BellSoft, Temurin, Corretto, GraalVM), keyword BFS, Microsoft Store, `where` command, Chocolatey, Scoop, JetBrains bundled JDK.
  - **Linux**: walkdir over `/usr/lib/jvm`, `/usr/java`, `/opt`, `/usr/local`, plus SDKMAN, JBang, asdf‑vm, JetBrains bundled JDK, Minecraft runtime.
  - **macOS**: `/Library/Java/JavaVirtualMachines`, `/usr/libexec/java_home`, plus SDKMAN, JBang, asdf‑vm, Homebrew, JetBrains bundled JDK, Minecraft runtime.
  - **All platforms**: `$JAVA_HOME` is always checked first.
- **Structured metadata** – `jmr_java_info` provides name, version, vendor, architecture, `JAVA_HOME`, parsed `jmr_java_version`, and JDK capabilities.
- **Version matching** – `jmr_best_match()` and `jmr_filter_by_version()` let you pick the right Java by version requirement (`"17"`, `"17.0"`, `"17.0.2"`).
- **Execution control** – Run JARs or main classes with `jmr_java_runner`: classpath, module path, `--add-opens`/`--add-exports`, system properties, memory limits, environment variables, working directory, process timeout, I/O redirection with append mode.
- **TTL caching** – `jmr_java_cache` avoids redundant full‑disk scans (default 300 s TTL).
- **Parallel search** – Optional `parallel` feature enables pthread‑powered concurrent JavaInfo resolution.
- **Download** – Optional `download` feature for async, resumable, parallel‑chunked JDK downloads with automatic extraction (ZIP / tar.gz).
- **Nested JRE dedup** – Automatically removes bundled JREs that are sub‑directories of a parent JDK.

## Build

```bash
make              # build debug (shared + static library)
make build.release  # build release
make clean        # clean build artifacts
```

### Optional features

```bash
make FEATURES="everything"        # Everything SDK on Windows
make FEATURES="download"          # JDK download (requires libcurl)
make FEATURES="parallel"          # parallel search (requires pthread)
make FEATURES="everything download parallel"  # all features
```

### Output

| Path | Description |
|---|---|
| `target/debug/javamgr.dll` | Shared library (Windows) |
| `target/debug/libjavamgr.a`  | Static library |
| `target/debug/libjavamgr.so` | Shared library (Linux/macOS) |

## Usage

### Locate Java installations

```c
#include <javamgr/search.h>
#include <javamgr/info.h>
#include <stdio.h>

int main(void) {
    jmr_java_info** list = jmr_search_quick();
    if (!list) {
        printf("No Java found.\n");
        return 1;
    }
    int n = jmr_java_info_get_array_len(list);
    printf("Found %d installation(s):\n", n);
    for (int i = 0; i < n; i++) {
        printf("  %s %s\n",
               jmr_java_info_get_name(list[i]),
               jmr_java_info_get_version(list[i]));
    }
    jmr_java_info_array_free(list);
    return 0;
}
```

### Check JAVA_HOME

```c
#include <javamgr/search.h>
#include <javamgr/info.h>
#include <stdio.h>

int main(void) {
    jmr_java_info* java = jmr_get_javahome();
    if (!java) {
        printf("JAVA_HOME not set.\n");
        return 1;
    }
    printf("Name:       %s\n", jmr_java_info_get_name(java));
    printf("Version:    %s\n", jmr_java_info_get_version(java));
    printf("Vendor:     %s\n", jmr_java_info_get_vendor(java));
    printf("Arch:       %s\n", jmr_java_info_get_architecture(java));
    printf("JAVA_HOME:  %s\n", jmr_java_info_get_homepath(java));
    jmr_java_info_free(java);
    return 0;
}
```

### Execute a Java program

```c
#include <javamgr/execute.h>
#include <javamgr/search.h>
#include <stdio.h>

int main(void) {
    jmr_java_info* java = jmr_get_javahome();
    if (!java) return 1;

    jmr_java_redirect* redir = jmr_java_redirect_new();
    jmr_java_redirect_set_output(redir, "app.log");
    jmr_java_redirect_set_error(redir, "err.log");

    const char* err = jmr_java_runner_new()
        ->java(java)
        ->jar("myapp.jar")
        ->min_memory(256 * 1024 * 1024)
        ->max_memory(1024 * 1024 * 1024)
        ->arg("--verbose")
        ->redirect(redir)
        ->execute();

    if (err) {
        fprintf(stderr, "Error: %s\n", err);
        jmr_free_string(err);
    }

    jmr_java_info_free(java);
    return 0;
}
```

### Version matching

```c
#include <javamgr/version.h>
#include <javamgr/search.h>
#include <stdio.h>

int main(void) {
    jmr_java_info** all = jmr_search_quick();

    jmr_java_info* best = jmr_best_match(all, "17");
    if (best)
        printf("Best Java 17: %s\n", jmr_java_info_get_version(best));

    jmr_java_info** j11 = jmr_filter_by_version(all, "11");
    int n = jmr_java_info_get_array_len(j11);
    printf("Java 11 installations: %d\n", n);

    free(j11);
    jmr_java_info_array_free(all);
    return 0;
}
```

### Cached search

```c
#include <javamgr/cache.h>
#include <javamgr/search.h>
#include <stdio.h>

int main(void) {
    jmr_java_cache* cache = jmr_java_cache_new(300);

    // First call runs full search, subsequent calls return cached
    jmr_java_info** result = jmr_java_cache_get_or_refresh(cache, jmr_search_full);

    // Force a refresh
    result = jmr_java_cache_force_refresh(cache, jmr_search_full);

    jmr_java_cache_free(cache);
    return 0;
}
```

### Filter by version requirement

| Requirement | Matches |
|---|---|
| `"17"` | Any Java 17 (major == 17) |
| `"17.0"` | Any Java 17.0.x |
| `"17.0.2"` | Exact version 17.0.2 |

## Search strategy

### full_search() details

| Platform | Search locations |
|---|---|
| **Windows** | `$JAVA_HOME` → Registry (HKLM+HKCU for JavaSoft, Azul, BellSoft, Temurin, Corretto, GraalVM) → BFS on all drives → Microsoft Store → `where java` → Chocolatey → Scoop → JetBrains IDE bundled JDK |
| **Linux** | `$JAVA_HOME` → `/usr/lib/jvm` → `/usr/java` → `/opt` → `/usr/local` → SDKMAN → JBang → asdf‑vm → JetBrains bundled JDK → Minecraft runtime |
| **macOS** | `$JAVA_HOME` → `/Library/Java/JavaVirtualMachines` → `~/Library/Java/JavaVirtualMachines` → `/usr/libexec/java_home` → SDKMAN → JBang → asdf‑vm → Homebrew → JetBrains bundled JDK → Minecraft runtime |

Nested JRE deduplication: When both a JDK and its bundled JRE are discovered, only the JDK-level installation is kept. Standalone JREs are unaffected.

### deep_search()

On Windows, when the `everything` feature is enabled and the Everything SDK is available, `deep_search()` uses it for near‑instant results. In all other cases it falls back to `full_search()`.

## Build & run examples

```bash
make example name=quick-start
make example name=java-home
make example name=execute
make example name=search
make example name=version-match
```

## Run tests

```bash
make test
```

## Platform compatibility

| Feature | Windows | Linux | macOS |
|---|---|---|---|
| PATH search | ✓ | ✓ | ✓ |
| JAVA_HOME | ✓ | ✓ | ✓ |
| Registry scan | ✓ | — | — |
| Everything SDK (optional) | ✓ | — | — |
| BFS keyword scan | ✓ | — | — |
| Microsoft Store | ✓ | — | — |
| `where` / `which` | ✓ | ✓ | ✓ |
| Chocolatey | ✓ | — | — |
| Scoop | ✓ | — | — |
| Homebrew | — | — | ✓ |
| SDKMAN | — | ✓ | ✓ |
| JBang | — | ✓ | ✓ |
| asdf‑vm | — | ✓ | ✓ |
| JetBrains JBR | ✓ | ✓ | ✓ |
| Minecraft runtime | ✓ | ✓ | ✓ |
| `/usr/lib/jvm` | — | ✓ | — |
| `/Library/Java` | — | — | ✓ |
| `java_home` tool | — | — | ✓ |

## API overview

| Function / Method | Description |
|---|---|
| `jmr_search_quick()` | PATH + well-known directories — fastest |
| `jmr_search_full()` | All scanners: registry, BFS, package managers, IDE paths |
| `jmr_search_deep()` | Everything SDK (Windows, optional) or full_search |
| `jmr_parallel_full_search()` | Same as full_search with pthread parallelism |
| `jmr_get_javahome()` | Returns the Java pointed to by `$JAVA_HOME` |
| `jmr_filter_by_version(javas, req)` | Returns installations matching a version requirement |
| `jmr_best_match(javas, req)` | Returns the highest‑versioned match |
| `jmr_java_cache_new(ttl)` | TTL cache wrapper for search results |
| `jmr_java_info_is_jdk(info)` | Returns 1 if javac is present (full JDK) |
| `jmr_java_info_get_capabilities(info)` | Returns list of available JDK tools |
| `jmr_java_info_execute(info, args)` | Run java with arguments |
| `jmr_java_runner_new()` | Builder for configuring and executing Java programs |
| `jmr_java_redirect_new()` | Configure I/O redirection |

## License

This project is licensed under either of:

- [MIT License](LICENSE-MIT.txt)
- [Apache License, Version 2.0](LICENSE-APACHE.txt)

at your option.
