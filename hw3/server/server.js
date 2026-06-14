/**
 * 聊天室后端服务
 * @module server
 */

const fs = require('fs')
const http = require('http')
const path = require('path')

const express = require('express')
const multer = require('multer')
const { WebSocketServer } = require('ws')

/** Express 应用 */
const app = express()
/** HTTP 服务器 */
const server = http.createServer(app)

app.use(express.static('public'))

// --- 上传配置 ---

/** 上传文件目录 */
const uploadDir = path.join(__dirname, 'public', 'uploads')
if (!fs.existsSync(uploadDir)) fs.mkdirSync(uploadDir, { recursive: true })

fs.readdirSync(uploadDir).forEach(f => fs.unlinkSync(path.join(uploadDir, f)))

const storage = multer.diskStorage({
  destination: uploadDir,
  filename: (req, file, cb) => {
    const ext = path.extname(file.originalname)
    cb(null, Date.now() + '-' + Math.round(Math.random() * 1e9) + ext)
  }
})
const upload = multer({ storage, limits: { fileSize: 100 * 1024 * 1024 } })

// --- 在线用户与聊天记录 ---

/** 在线用户映射: ws → name */
const clients = new Map()
/** 聊天记录环形队列 */
const messageHistory = []
/** 历史记录最大条数 */
const MAX_HISTORY = 100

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

wss.on('connection', (ws, req) => {
  log('新连接 ' + (req.headers['x-forwarded-for'] || req.socket.remoteAddress))

  ws.on('message', (raw) => {
    let msg
    try { msg = JSON.parse(raw) } catch { return }

    if (msg.type === 'join' && msg.name) {
      clients.set(ws, msg.name)
      log(msg.name + ' 加入，在线 ' + clients.size + ' 人')
      const joinMsg = { type: 'system', text: msg.name + ' 加入聊天室' }
      ws.send(JSON.stringify({ type: 'history', messages: messageHistory }))
      pushHistory(joinMsg)
      broadcast(joinMsg)
    }

    if (msg.type === 'chat') {
      const name = clients.get(ws)
      if (!name) return
      log(name + ': ' + (msg.text || '(空)').slice(0, 40))
      const chatMsg = { type: 'chat', name, text: msg.text || '', time: Date.now() }
      pushHistory(chatMsg)
      broadcast(chatMsg)
    }
  })

  ws.on('close', () => {
    const name = clients.get(ws)
    if (name) {
      clients.delete(ws)
      log(name + ' 退出，在线 ' + clients.size + ' 人')
      const leaveMsg = { type: 'system', text: name + ' 退出聊天室' }
      pushHistory(leaveMsg)
      broadcast(leaveMsg)
    }
  })
})

app.post('/upload', upload.single('file'), (req, res) => {
  if (!req.file) return res.status(400).json({ error: 'no file' })

  const url = '/uploads/' + req.file.filename
  const fileType = req.file.mimetype.startsWith('video/') ? 'video' :
    req.file.mimetype.startsWith('image/') ? 'image' :
      req.file.mimetype.startsWith('audio/') ? 'audio' : 'file'

  const mb = (req.file.size / 1024 / 1024).toFixed(1)
  log((req.body.name || '匿名') + ' 上传 ' + req.file.originalname + ' ' + mb + 'MB')

  const chatMsg = {
    type: 'chat',
    name: req.body.name || '匿名',
    text: '',
    time: Date.now(),
    file: { url, name: req.file.originalname, type: fileType }
  }
  pushHistory(chatMsg)
  broadcast(chatMsg)

  res.json({ url, name: req.file.originalname, type: fileType })
})

/** 服务监听端口 */
const PORT = process.env.PORT || 4321
server.listen(PORT, () => log('服务启动，端口 ' + PORT))
