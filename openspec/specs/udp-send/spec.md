# udp-send Specification

## Purpose
TBD - created by archiving change add-udp-length-mode. Update Purpose after archive.
## Requirements
### Requirement: UDP Send Length Mode
UDP send命令 SHALL支持 `length` 模式，通过配置文件中的 `mode` 字段指定。在此模式下，系统 SHALL动态生成指定长度的UDP payload，第一个字节为包序号（从0开始递增），其余字节填充0x00。

#### Scenario: Length mode basic send
- **WHEN** config specifies `"mode": "length"` and `"payload_size": 64
- **THEN** system generates 64-byte payload with first byte as packet number
- **AND** remaining 63 bytes are set to 0x00

#### Scenario: Packet number increment
- **WHEN** sending multiple packets in length mode with count > 1
- **THEN** each packet's first byte increments (0x00, 0x01, 0x02, ...)

### Requirement: UDP Send Mode Selection
UDP send命令 SHALL根据配置文件中的 `mode` 字段选择发送模式。`mode` 字段为字符串类型，支持 `file` 和 `length` 两个值。当 `mode` 为 `file` 或未指定时，使用现有文件模式；当 `mode` 为 `length` 时，使用长度模式。

#### Scenario: File mode selection
- **WHEN** config specifies `"mode": "file"` or no mode field
- **THEN** system uses `payload_file` to load payload from file

#### Scenario: Length mode selection
- **WHEN** config specifies `"mode": "length"`
- **THEN** system uses `payload_size` to generate payload dynamically

### Requirement: Mode Mutual Exclusivity
UDP send命令 SHALL确保 `file` 模式和 `length` 模式互斥。系统 SHALL在配置解析阶段检查模式设置，并根据所选模式要求相应的必填参数。

#### Scenario: Length mode requires payload_size
- **WHEN** mode is "length" but `payload_size` is not specified
- **THEN** system reports error requiring payload_size

#### Scenario: File mode requires payload_file
- **WHEN** mode is "file" or default but `payload_file` is not specified
- **THEN** system reports error requiring payload_file

