/**
 * IoT 聊天室前端客户端
 * @module client
 */

const chatbox = document.getElementById('chatbox')
const msgInput = document.getElementById('msgInput')
const sendBtn = document.getElementById('sendBtn')

/** 当前用户名称 */
let myName = ''
/** 重连定时器 */
let reconnectTimer = null
/** WebSocket 连接实例 */
let ws

/**
 * 滚动聊天框到最底部
 */
function scrollBottom() {
  chatbox.scrollTop = chatbox.scrollHeight
}

/**
 * 格式化设备数据为可读字符串
 *
 * @param {Object} data - 设备上报或查询返回的数据
 * @returns {string} 格式化后的字符串
 */
function formatData(data) {
  if (!data) return 'no data'
  if (data.value !== undefined && data.unit) return data.value + data.unit
  if (data.status !== undefined) return data.status
  return JSON.stringify(data)
}

/**
 * 添加系统消息到聊天框
 *
 * @param {string} text - 消息文本
 */
function appendSystem(text) {
  const div = document.createElement('div')
  div.className = 'system-msg'
  div.textContent = '[系统] ' + text
  chatbox.appendChild(div)
  scrollBottom()
}

/**
 * 添加聊天气泡到聊天框
 *
 * @param {string} name - 发送者名称
 * @param {string} text - 消息内容
 */
function appendChat(name, text) {
  const div = document.createElement('div')
  div.className = 'chat-msg'

  const nameSpan = document.createElement('span')
  nameSpan.className = 'name'
  nameSpan.textContent = name
  div.appendChild(nameSpan)

  const bubble = document.createElement('div')
  bubble.className = 'bubble'

  const textDiv = document.createElement('div')
  textDiv.className = 'text'
  textDiv.textContent = text
  bubble.appendChild(textDiv)

  div.appendChild(bubble)
  chatbox.appendChild(div)
  scrollBottom()
}

/**
 * 建立 WebSocket 连接并绑定消息事件
 */
function connect() {
  ws = new WebSocket((location.protocol === 'https:' ? 'wss://' : 'ws://') + location.host + '/ws')

  ws.onopen = () => {
    if (!myName) myName = prompt('请输入你的昵称')
    if (!myName) myName = '匿名' + Math.floor(Math.random() * 1000)
    ws.send(JSON.stringify({ type: 'join', name: myName, role: 'web' }))
  }

  ws.onmessage = (event) => {
    const msg = JSON.parse(event.data)

    if (msg.type === 'history') {
      for (const m of msg.messages) {
        if (m.type === 'system') appendSystem(m.text)
        if (m.type === 'chat') appendChat(m.name, m.text)
        if (m.type === 'data-update') appendSystem(m.name + ' | ' + formatData(m.data))
      }
    }

    if (msg.type === 'system') {
      appendSystem(msg.text)
    }

    if (msg.type === 'chat') {
      appendChat(msg.name, msg.text)
    }

    if (msg.type === 'data-update') {
      appendSystem(msg.name + ' | ' + formatData(msg.data))
    }

    if (msg.type === 'query-result') {
      appendChat(msg.name, formatData(msg.data))
    }
  }

  ws.onclose = () => {
    if (reconnectTimer) return
    appendSystem('连接已断开，3秒后自动重连...')
    reconnectTimer = setTimeout(() => {
      reconnectTimer = null
      chatbox.innerHTML = ''
      connect()
    }, 3000)
  }
}

/**
 * 发送消息：解析斜杠命令或发送普通文字
 */
function sendText() {
  const text = msgInput.value.trim()
  if (!text) return

  if (text === '/help') {
    appendChat('help',
      '/query <设备>    查询 (temp smoke fan lamp alarm)\n' +
      '/control <设备> <on|off|alarm|silence>    控制设备\n' +
      '/help    显示此帮助')
    msgInput.value = ''
    return
  }

  if (text.startsWith('/query ')) {
    ws.send(JSON.stringify({ type: 'chat', text }))
    ws.send(JSON.stringify({ type: 'query', target: text.slice(7) }))
  } else if (text.startsWith('/control ')) {
    const parts = text.slice(9).split(' ')
    ws.send(JSON.stringify({ type: 'chat', text }))
    ws.send(JSON.stringify({ type: 'control', target: parts[0], command: parts[1] }))
  } else {
    ws.send(JSON.stringify({ type: 'chat', text }))
  }
  msgInput.value = ''
}

connect()
sendBtn.onclick = sendText
msgInput.onkeydown = (e) => { if (e.key === 'Enter') sendText() }
