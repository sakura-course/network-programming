/**
 * IoT 聊天室后端服务
 * @module server
 */

const http = require('http')

const express = require('express')
const { WebSocketServer } = require('ws')

/** Express 应用 */
const app = express()
/** HTTP 服务器 */
const server = http.createServer(app)

app.use(express.static('public'))

// --- 在线用户与聊天记录 ---

/** 在线用户映射: ws → {name, role, deviceType, lastData} */
const clients = new Map()
/** 聊天记录环形队列 */
const messageHistory = []
/** 历史记录最大条数 */
const MAX_HISTORY = 100

// --- 联动规则 ---

/** 联动规则表：状态机防重复触发 */
const linkageRules = [
  { watch: 'temp', on: d => d.value > 30, target: 'fan', onCmd: 'on', offCmd: 'off', active: false },
  { watch: 'smoke', on: d => d.value > 100, target: 'alarm', onCmd: 'alarm', offCmd: 'silence', active: false }
]

/**
 * 将消息推入历史记录环形队列
 *
 * @param {Object} msg - 消息对象
 */
function pushHistory(msg) {
  messageHistory.push(msg)
  if (messageHistory.length > MAX_HISTORY) messageHistory.shift()
}

/**
 * 输出带时间戳的日志到控制台
 *
 * @param {string} msg - 日志内容
 */
function log(msg) {
  const t = new Date().toLocaleTimeString('zh-CN', { hour12: false })
  console.log(`[${t}] ${msg}`)
}

/** WebSocket 服务器 */
const wss = new WebSocketServer({ server, path: '/ws' })

/**
 * 广播消息给所有在线客户端
 *
 * @param {Object} msg - 待广播的消息对象
 */
function broadcast(msg) {
  const data = JSON.stringify(msg)
  for (const [ws] of clients) {
    if (ws.readyState === 1) ws.send(data)
  }
}

/**
 * 按名称查找客户端
 *
 * @param {string} name - 客户端名称
 * @returns {Object|null} 包含 ws 和 info 的对象，不存在时返回 null
 */
function findClientByName(name) {
  for (const [ws, info] of clients) {
    if (info.name === name) return { ws, info }
  }
  return null
}

/**
 * 检查联动规则：根据设备数据判断是否触发/解除联动
 *
 * @param {string} nodeName - 上报数据的节点名称
 * @param {Object} data - 上报的数据
 */
function checkLinkageRules(nodeName, data) {
  for (const rule of linkageRules) {
    if (rule.watch !== nodeName) continue
    const triggered = rule.on(data)
    if (triggered && !rule.active) {
      rule.active = true
      const target = findClientByName(rule.target)
      if (target) {
        target.ws.send(JSON.stringify({ type: 'command', command: rule.onCmd }))
        const linkMsg = { type: 'system', text: '[联动] ' + nodeName + ' → ' + rule.target + ' ' + rule.onCmd }
        pushHistory(linkMsg)
        broadcast(linkMsg)
        log('联动: ' + nodeName + ' → ' + rule.target + ' ' + rule.onCmd)
      }
    } else if (!triggered && rule.active) {
      rule.active = false
      const target = findClientByName(rule.target)
      if (target) {
        target.ws.send(JSON.stringify({ type: 'command', command: rule.offCmd }))
        const linkMsg = { type: 'system', text: '[联动] ' + nodeName + ' → ' + rule.target + ' ' + rule.offCmd }
        pushHistory(linkMsg)
        broadcast(linkMsg)
        log('联动: ' + nodeName + ' → ' + rule.target + ' ' + rule.offCmd)
      }
    }
  }
}

wss.on('connection', (ws, req) => {
  log('新连接 ' + (req.headers['x-forwarded-for'] || req.socket.remoteAddress))

  ws.on('message', (raw) => {
    let msg
    try { msg = JSON.parse(raw) } catch { return }

    if (msg.type === 'join' && msg.name) {
      const role = msg.role || 'web'
      clients.set(ws, { name: msg.name, role, deviceType: msg.deviceType || null, lastData: null })
      const label = role === 'iot' ? msg.name + ' (IoT)' : msg.name
      log(label + ' 加入，在线 ' + clients.size)
      const joinMsg = { type: 'system', text: label + ' 加入聊天室' }
      ws.send(JSON.stringify({ type: 'history', messages: messageHistory }))
      pushHistory(joinMsg)
      broadcast(joinMsg)
    }

    if (msg.type === 'chat') {
      const info = clients.get(ws)
      if (!info) return
      log(info.name + ': ' + (msg.text || '').slice(0, 40))
      const chatMsg = { type: 'chat', name: info.name, text: msg.text || '', time: Date.now() }
      pushHistory(chatMsg)
      broadcast(chatMsg)
    }

    if (msg.type === 'report') {
      const info = clients.get(ws)
      if (!info || info.role !== 'iot') return
      info.lastData = msg.data
      broadcast({ type: 'data-update', name: info.name, data: msg.data })
      checkLinkageRules(info.name, msg.data)
    }

    if (msg.type === 'query') {
      const info = clients.get(ws)
      const target = findClientByName(msg.target)
      if (target && info) {
        ws.send(JSON.stringify({ type: 'query-result', name: msg.target, data: target.info.lastData }))
        log(info.name + ' 查询 ' + msg.target)
      }
    }

    if (msg.type === 'control') {
      const info = clients.get(ws)
      const target = findClientByName(msg.target)
      if (target && info) {
        target.ws.send(JSON.stringify({ type: 'command', command: msg.command }))
        const chatMsg = { type: 'chat', name: info.name, text: msg.command + ' → ' + msg.target, time: Date.now() }
        pushHistory(chatMsg)
        broadcast(chatMsg)
        log(info.name + ' 控制 ' + msg.target + ' ' + msg.command)
      }
    }
  })

  ws.on('close', () => {
    const info = clients.get(ws)
    if (info) {
      clients.delete(ws)
      const label = info.role === 'iot' ? info.name + ' (IoT)' : info.name
      log(label + ' 退出，在线 ' + clients.size)
      const leaveMsg = { type: 'system', text: label + ' 退出聊天室' }
      pushHistory(leaveMsg)
      broadcast(leaveMsg)
    }
  })
})

/** 服务监听端口 */
const PORT = process.env.PORT || 4321
server.listen(PORT, () => log('服务启动，端口 ' + PORT))
