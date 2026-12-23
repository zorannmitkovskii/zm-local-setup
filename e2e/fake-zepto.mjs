// A stand-in for the ZeptoMail API, for the local end-to-end run only.
//
// Accepts what both ZeptoMail clients send (POST /v1.1/email) and keeps the
// messages in memory so a test can read the verification code or invite link
// a real user would have got. The Authorization header is never stored or
// printed: locally it may still carry a real key.
import http from 'node:http'

const PORT = Number(process.env.PORT || 8099)
let messages = []

function send(res, status, body) {
  res.writeHead(status, { 'Content-Type': 'application/json' })
  res.end(JSON.stringify(body))
}

http.createServer((req, res) => {
  const url = new URL(req.url, 'http://fake')
  if (req.method === 'POST' && url.pathname === '/v1.1/email') {
    let raw = ''
    req.on('data', (c) => { raw += c })
    req.on('end', () => {
      try {
        const mail = JSON.parse(raw)
        const to = (mail.to || []).map((t) => t.email_address?.address?.toLowerCase())
        messages.push({ to, subject: mail.subject, html: mail.htmlbody || '', at: Date.now() })
        console.log(`[fake-zepto] '${mail.subject}' -> ${to.join(', ')}`)
        send(res, 201, { data: [{ code: 'EM_202', message: 'OK' }] })
      } catch {
        send(res, 400, { error: 'bad json' })
      }
    })
    return
  }
  if (req.method === 'GET' && url.pathname === '/messages') {
    const to = url.searchParams.get('to')?.toLowerCase()
    return send(res, 200, to ? messages.filter((m) => m.to.includes(to)) : messages)
  }
  if (req.method === 'DELETE' && url.pathname === '/messages') {
    messages = []
    return send(res, 204, {})
  }
  if (url.pathname === '/health') return send(res, 200, { ok: true })
  send(res, 404, { error: 'not found' })
}).listen(PORT, () => console.log(`[fake-zepto] listening on ${PORT}`))
