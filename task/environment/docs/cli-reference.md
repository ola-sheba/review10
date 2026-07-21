# kalman_analyzer CLI

Binary path after build: `/app/build/kalman_analyzer`

Exit codes: `0` success, `1` operational failure, `2` invalid usage.

Subcommands are documented in each milestone instruction. Rebuild after editing sources:

```bash
cmake -S /app -B /app/build -DCMAKE_BUILD_TYPE=Release
cmake --build /app/build --target kalman_analyzer -j"$(nproc)"
```
