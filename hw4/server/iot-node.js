/**
 * IoT 设备模拟节点
 * @module iot-node
 */

const { consolo } = require('@yingluan/consolo')
const { WebSocket } = require('ws')

/** WebSocket 服务器地址 */
const HOST = 'ws://localhost:4321/ws'
/** 设备类型（命令行参数） */
const type = process.argv[2] || 'temperature'

/**
 * 生成指定范围内的随机浮点数
 *
 * @param {number} min - 最小值
 * @param {number} max - 最大值
 * @returns {string} 格式化后的随机值（保留一位小数）
 */
function rand(min, max) {
  return (min + Math.random() * (max - min)).toFixed(1)
}

/** 设备配置表：定义各类型设备的名称、类型、上报间隔与数据逻辑 */
const configs = {
  temperature: {
    name: 'temp',
    deviceType: 'sensor',
    interval: 10000,
    reportData() { return { value: Number(rand(20, 35)), unit: '°C' } }
  },
  smoke: {
    name: 'smoke',
    deviceType: 'sensor',
    interval: 11000,
    reportData() { return { value: Number(rand(0, 200)), unit: 'ppm' } }
  },
  fan: {
    name: 'fan',
    deviceType: 'actuator',
    interval: 12000,
    state: 'off',
    reportData() { return { status: this.state } },
    onCommand(cmd) { this.state = (cmd === 'on') ? 'on' : 'off' }
  },
  lamp: {
    name: 'lamp',
    deviceType: 'actuator',
    interval: 13000,
    state: 'off',
    reportData() { return { status: this.state } },
    onCommand(cmd) { this.state = (cmd === 'on') ? 'on' : 'off' }
  },
  alarm: {
    name: 'alarm',
    deviceType: 'actuator',
    interval: 14000,
    state: 'silent',
    reportData() { return { status: this.state } },
    onCommand(cmd) { this.state = cmd }
  }
}

const cfg = configs[type]
if (!cfg) {
  consolo.withTag('iot').error('Unknown device type: ' + type)
  consolo.withTag('iot').error('Usage: node iot-node.js <temperature|smoke|fan|lamp|alarm>')
  process.exit(1)
}

const ws = new WebSocket(HOST)

ws.on('open', () => {
  consolo.withTag(cfg.name).info('已连接')
  ws.send(JSON.stringify({ type: 'join', name: cfg.name, role: 'iot', deviceType: cfg.deviceType }))

  setInterval(() => {
    const data = cfg.reportData()
    ws.send(JSON.stringify({ type: 'report', data }))
    consolo.withTag(cfg.name).info('上报 ' + JSON.stringify(data))
  }, cfg.interval)
})

ws.on('message', (raw) => {
  const msg = JSON.parse(raw.toString())
  if (msg.type === 'command' && cfg.onCommand) {
    cfg.onCommand(msg.command)
    consolo.withTag(cfg.name).info('收到指令: ' + msg.command + ' → ' + (cfg.state || cfg.reportData().status))
  }
})

ws.on('close', () => {
  consolo.withTag(cfg.name).info('连接断开')
  process.exit(0)
})
