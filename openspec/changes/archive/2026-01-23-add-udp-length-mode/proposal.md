# Change: Add UDP Send Length Mode

## Why
当前 `udp send` 命令仅支持从文件读取payload的 `file` 模式。用户需要一种更简单的方式来生成测试流量，无需预先创建payload文件。添加 `length` 模式可以动态生成指定长度的UDP payload，首字节表示包序号，其余字节填充0。

## What Changes
- 新增 `mode` 配置选项，支持 `file` 和 `length` 两种模式
- `length` 模式下：动态生成payload，第一个字节为包序号(0x00, 0x01, ...)，其余填充0x00
- 保持现有 `file` 模式完全兼容
- 根据 `mode` 参数决定使用哪种payload生成方式

## Impact
- Affected specs: `udp-send`
- Affected code:
  - [src/udp.c](src/udp.c) - 主逻辑修改
  - [examples/config.json](examples/config.json) - 添加示例配置
