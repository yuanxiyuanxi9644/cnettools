## Context
当前UDP send命令仅支持从文件读取payload。需要增加一种无需预先创建payload文件的发送模式，直接指定payload长度动态生成测试数据。

## Goals / Non-Goals
- Goals:
  - 通过配置文件选择发送模式（file/length）
  - length模式下动态生成payload，首字节为包序号
  - 保持file模式的完全向后兼容
- Non-Goals:
  - 不添加新的命令行参数
  - 不改变现有命令行的使用方式

## Decisions
- 使用 `mode` 字段（字符串）区分模式：`"file"` 或 `"length"`
- file模式：使用现有 `payload_file` 字段
- length模式：使用 `payload_size` 字段指定长度，动态生成
- 互斥性检查：两种模式二选一

## Implementation Approach
```c
// payload生成函数
int prepare_payload(char **out, size_t *out_size,
                   const char *mode,
                   const char *payload_file,
                   size_t payload_size,
                   int packet_number)
{
    if (mode && strcmp(mode, "length") == 0) {
        // length模式：动态生成
        char *buf = malloc(payload_size);
        if (!buf) return -1;
        memset(buf, 0, payload_size);
        buf[0] = (char)packet_number;  // 首字节为包序号
        *out = buf;
        *out_size = payload_size;
    } else {
        // file模式（默认）：从文件读取
        return load_payload(payload_file, out, out_size);
    }
    return 0;
}
```

## Validation
- 编译无警告
- 两种模式可正常切换
- length模式发送的数据符合预期格式
