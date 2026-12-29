# Prism Launcher 国内镜像加速补丁（BMCLAPI + MCIM）

把 Prism Launcher 的下载线路从 Mojang / Modrinth / CurseForge 官方站切到国内镜像，无需代理即可拉到完整游戏文件、资源包、整合包依赖。

- 基线：PrismLauncher `40dc36e`（2026-12-21），Launcher 版本 12.0.0
- 改动：4 个文件、+321 行，新增 `launcher/net/MirrorTable.{h,cpp}`，`Request.cpp` 三个钩子，`CMakeLists.txt` 注册源文件
- 补丁文件：`0001-bmclapi-mirror.patch`

---

## 1. 行为

所有走 `Request` 的下载请求在**发送前**改写 URL：

1. 取逻辑 URL，按前缀表匹配（最长前缀优先）；
2. 命中则替换前缀，路径与 query 原样保留；
3. 发送失败计数按 host 累计，同一 host 连续失败 ≥ 3 次时，本进程内自动退回官方源；
4. 成功一次即清零该 host 的失败计数；
5. 缓存键（`MetaCacheSink`）在改写前就按逻辑 URL 建立，所以镜像命中不会污染缓存一致性，也不会重复下载。

**镜像不影响校验**：`ChecksumValidator`、`HttpMetaCache` 都在 sink 侧按逻辑 URL 工作，哈希与元数据校验照旧。

---

## 2. 内置规则（12 条 game + 4 条 mod）

### game 组（默认启用，走 BMCLAPI）

| 逻辑前缀 | 镜像前缀 |
|---|---|
| `https://piston-meta.mojang.com/` | `https://bmclapi2.bangbang93.com/` |
| `https://launchermeta.mojang.com/` | `https://bmclapi2.bangbang93.com/` |
| `https://piston-data.mojang.com/` | `https://bmclapi2.bangbang93.com/` |
| `https://launcher.mojang.com/` | `https://bmclapi2.bangbang93.com/` |
| `https://resources.download.minecraft.net/` | `https://bmclapi2.bangbang93.com/assets/` |
| `https://libraries.minecraft.net/` | `https://bmclapi2.bangbang93.com/maven/` |
| `https://maven.minecraftforge.net/` | `https://bmclapi2.bangbang93.com/maven/` |
| `https://files.minecraftforge.net/maven/` | `https://bmclapi2.bangbang93.com/maven/` |
| `https://maven.neoforged.net/releases/` | `https://bmclapi2.bangbang93.com/maven/` |
| `https://meta.fabricmc.net/` | `https://bmclapi2.bangbang93.com/fabric-meta/` |
| `https://maven.fabricmc.net/` | `https://bmclapi2.bangbang93.com/maven/` |
| `https://maven.quiltmc.org/repository/release/` | `https://bmclapi2.bangbang93.com/maven/` |

### mod 组（默认关闭，走 MCIM）

| 逻辑前缀 | 镜像前缀 |
|---|---|
| `https://api.modrinth.com/` | `https://mod.mcimirror.top/modrinth/` |
| `https://cdn.modrinth.com/` | `https://mod.mcimirror.top/` |
| `https://api.curseforge.com/` | `https://mod.mcimirror.top/curseforge/` |
| `https://edge.forgecdn.net/` | `https://mod.mcimirror.top/` |

mod 组默认关：MCIM 属于第三方公共镜像，稳定性不如 BMCLAPI。要开：`MirrorsModPlatforms=true`。

---

## 3. 配置项（写在 `accounts.json` 里）

Prism 的 `accounts.json` 同时存全局设置键值，改完重启即可生效。

```json
{
  "MirrorsEnabled": true,
  "MirrorsMode": "mirrorfirst",
  "MirrorsModPlatforms": false,
  "MirrorsCustom": "[{\"from\":\"https://example.com/files/\",\"to\":\"https://mirror.example.com/files/\"}]",
  "MirrorsDisabled": "https://maven.neoforged.net/,https://files.minecraftforge.net/"
}
```

| 键 | 类型 | 默认 | 说明 |
|---|---|---|---|
| `MirrorsEnabled` | bool | **true** | 总开关。**未写该键 = 开启**（代码里显式按"未设置即开"处理） |
| `MirrorsMode` | string | `mirrorfirst` | `mirrorfirst` 优先镜像、失败退回官方；`officialfirst` 先用官方、官方连挂 3 次才切镜像；`officialonly` 完全走官方（等于关闭改写） |
| `MirrorsModPlatforms` | bool | false | 是否启用 mod 组（Modrinth / CurseForge → MCIM） |
| `MirrorsCustom` | JSON string | 空 | 自定义规则数组，`from`/`to` 都是前缀，末尾 `/` 可省略，代码会自动补 |
| `MirrorsDisabled` | string | 空 | 逗号分隔的官方前缀，命中即跳过（用来排除某条内置规则） |

### 常用自定义规则

```json
"MirrorsCustom": "[
  {\"from\":\"https://download.minecraft.net/\",\"to\":\"https://bmclapi2.bangbang93.com/\"},
  {\"from\":\"https://maven.minecraftforge.net/\",\"to\":\"https://bmclapi2.bangbang93.com/maven/\"}
]"
```

自己搭的反代也可以挂进来，只要保持「前缀 → 前缀」的映射，路径原样拼接：

```json
"MirrorsCustom": "[{\"from\":\"https://libraries.minecraft.net/\",\"to\":\"https://mc.example.com/libraries/\"}]"
```

---

## 4. 应用补丁并构建

### 4.1 打补丁

```powershell
git clone https://github.com/PrismLauncher/PrismLauncher.git
cd PrismLauncher
git checkout 40dc36e340238f6966c5f343d2ecd05712079fbc   # 基线，避免上游漂移
git apply --check ..\prism-mirror\0001-bmclapi-mirror.patch
git apply ..\prism-mirror\0001-bmclapi-mirror.patch
```

`--check` 通过再真打。基线不同但 `Request.cpp` 相关区段没变时，`git apply -3` 可三方合并。

### 4.2 Windows 构建（MSVC + Qt 6）

```powershell
cmake -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH="C:/Qt/6.7.2/msvc2022_64" `
  -DENABLE_QT6=ON -DBUILD_TESTING=OFF
cmake --build build --target PrismLauncher
```

产物：`build/bin/PrismLauncher.exe`（`--target` 只编启动器本体，跳过 Java/运行时下载）。

也可以直接用交付目录里的 `apply.ps1`：

```powershell
.\apply.ps1 -Repo D:\src\PrismLauncher -Qt C:\Qt\6.7.2\msvc2022_64
```

### 4.3 Linux / macOS

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=$QT_PREFIX
cmake --build build --target PrismLauncher -j$(nproc)
```

---

## 5. 验证

1. **日志**：`--debug` 启动，搜索 `Request succeeded:` 后的 URL。改写前是 `piston-meta.mojang.com`，改写后应为 `bmclapi2.bangbang93.com`。日志里 `Request` 的 `m_url` 始终是逻辑 URL（缓存键），只有网络层 URL 变化——这是预期行为。
2. **抓包**：Wireshark / Fiddler 看 TLS SNI，应为 `bmclapi2.bangbang93.com`。
3. **端到端**：新建实例装 1.20.1 + Fabric，观察库与资源下载全部命中镜像；校验和不报错（`ChecksumValidator` 失败会明确报 hash mismatch，与镜像无关）。
4. **失败回退**：断网或用 hosts 把 `bmclapi2.bangbang93.com` 指向 `127.0.0.1`，同一 host 失败 3 次后日志应出现官方源 URL，下载继续。
5. **mod 组**：`MirrorsModPlatforms=true` 后刷新 Modrinth 搜索页，请求应打到 `mod.mcimirror.top`。

---

## 6. 回滚

```powershell
git apply --reverse 0001-bmclapi-mirror.patch
```

或在运行时把 `MirrorsEnabled` 设为 `false`（不必重编）。

---

## 7. 已知边界

- 只覆盖走 `Request` 的下载。**Java 运行时**（Adoptium / Microsoft Build of Minecraft 的 JRE）由 `JavaInstall`/`Meta` 另行请求，若它们复用 `Request` 则自动受益，否则需单独加规则——用 `MirrorsCustom` 补即可。
- 规则表是前缀匹配，**不做路径校验**。BMCLAPI 对 Mojang 路径一一对应；若某上游改成重定向，最长前缀规则仍然成立。
- 失败计数是**进程内**的，不持久化，重启清零。
- `MirrorsCustom` 是 JSON **字符串**而非对象数组，因为 Prism 的 settings 只存标量；写的时候记得转义。
- 非 http(s) 协议、`localhost`/`127.0.0.1`/`::1`、已命中镜像前缀的 URL 直接放行，不做改写。
