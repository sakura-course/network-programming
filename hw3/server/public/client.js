/**
 * 聊天室前端客户端
 * @module client
 */

const chatbox = document.getElementById('chatbox')
const msgInput = document.getElementById('msgInput')
const sendBtn = document.getElementById('sendBtn')
const fileInput = document.getElementById('fileInput')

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
 * 添加聊天气泡到聊天框（支持文字和媒体文件）
 *
 * @param {string} name - 发送者名称
 * @param {string} text - 消息内容
 * @param {Object} [file] - 可选的媒体文件信息
 */
function appendChat(name, text, file) {
  const div = document.createElement('div')
  div.className = 'chat-msg'

  const nameSpan = document.createElement('span')
  nameSpan.className = 'name'
  nameSpan.textContent = name
  div.appendChild(nameSpan)

  const bubble = document.createElement('div')
  bubble.className = 'bubble'

  if (text) {
    const textDiv = document.createElement('div')
    textDiv.className = 'text'
    textDiv.textContent = text
    bubble.appendChild(textDiv)
  }

  if (file) {
    let el
    if (file.type === 'video') {
      el = document.createElement('video')
      el.src = file.url
      el.controls = true
      el.playsInline = true
      el.preload = 'metadata'
    } else if (file.type === 'audio') {
      el = document.createElement('audio')
      el.src = file.url
      el.controls = true
    } else if (file.type === 'image') {
      el = document.createElement('img')
      el.src = file.url
      el.style.maxWidth = '100%'
      el.style.borderRadius = '6px'
    } else {
      el = document.createElement('a')
      el.href = file.url
      el.textContent = '下载: ' + file.name
      el.download = file.name
      el.style.color = '#5af'
    }
    if (el) bubble.appendChild(el)
  }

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
    ws.send(JSON.stringify({ type: 'join', name: myName }))
  }

  ws.onmessage = (event) => {
    const msg = JSON.parse(event.data)

    if (msg.type === 'history') {
      for (const m of msg.messages) {
        if (m.type === 'system') appendSystem(m.text)
        if (m.type === 'chat') appendChat(m.name, m.text, m.file || null)
      }
    }

    if (msg.type === 'system') {
      appendSystem(msg.text)
    }

    if (msg.type === 'chat') {
      appendChat(msg.name, msg.text, msg.file || null)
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
 * 发送文字消息
 */
function sendText() {
  const text = msgInput.value.trim()
  if (!text) return
  ws.send(JSON.stringify({ type: 'chat', text }))
  msgInput.value = ''
}

/**
 * 上传文件（带进度条）
 *
 * @param {File} file - 用户选择的文件
 */
function uploadFile(file) {
  if (!file) return

  const progressDiv = document.createElement('div')
  progressDiv.className = 'chat-msg'
  progressDiv.innerHTML =
    '<span class="name">' + myName + '</span>' +
    '<div class="bubble">' +
    '<div>发送文件: ' + file.name + '</div>' +
    '<div class="progress-bar"><div class="progress-fill"></div></div>' +
    '<span class="progress-text">0%</span>' +
    '</div>'
  chatbox.appendChild(progressDiv)
  scrollBottom()

  const fill = progressDiv.querySelector('.progress-fill')
  const pctText = progressDiv.querySelector('.progress-text')

  const xhr = new XMLHttpRequest()
  const formData = new FormData()
  formData.append('file', file)
  formData.append('name', myName)

  xhr.upload.onprogress = (e) => {
    if (e.lengthComputable) {
      const pct = Math.round(e.loaded / e.total * 100)
      fill.style.width = pct + '%'
      pctText.textContent = pct + '%'
    }
  }

  xhr.onload = () => {
    pctText.textContent = xhr.status === 200 ? '上传完成' : '上传失败'
    setTimeout(() => progressDiv.remove(), 2000)
  }
  xhr.onerror = () => { pctText.textContent = '上传失败' }

  xhr.open('POST', '/upload')
  xhr.send(formData)
  fileInput.value = ''
}

connect()
sendBtn.onclick = sendText
msgInput.onkeydown = (e) => { if (e.key === 'Enter') sendText() }
fileInput.onchange = () => uploadFile(fileInput.files[0])
document.getElementById('fileBtn').onclick = () => fileInput.click()
