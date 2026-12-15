import type { ReactNode } from 'react'
import { ArrowDown } from 'lucide-react'
import { Avatar, Bubble, Collapse, Phone, Stage, Stamp, Thread, Window, type Act } from '../../kit'
import '../telegram/telegram.css'
import './cam.css'
import PERSON from './frame-person.jpg'
import EMPTY from './frame-empty.jpg'

// esp32-security-cam, end to end: dashboard (dashboard.h) và bot (telegram.cpp) kể một lần báo động thật.
// Giờ, số đo, độ trễ và ảnh lấy từ log + thẻ SD của lần test firmware cuối (2026-11-02), xem REHEARSAL.md.
// Chỉ khác thực tế: thời gian rút gọn, và dòng ra/vào giữ theo yêu cầu W (xem REHEARSAL.md).
//
// Beats: PIR kích lúc đang bật báo động; còi + feed; bot gửi chữ, ảnh; còi tự tắt sau 30s; clip về sau;
// chủ nhà gửi /disarm.

const ALERT = '🚨 XÂM NHẬP: Phát hiện chuyển động (PIR) lúc 2026-11-02 21:27:50'
const CMD = '/disarm'

type S = {
  person: boolean; pir: boolean; siren: boolean; armed: boolean
  evAlert: boolean; evSiren: boolean; evSirenOff: boolean; evOff: boolean
  text: boolean; photo: boolean; sirenMsg: boolean; sirenOffMsg: boolean; clip: boolean
  draft: string; sent: boolean; reply: boolean; clock: string; uptime: string
}

const initial: S = {
  person: false, pir: false, siren: false, armed: true,
  evAlert: false, evSiren: false, evSirenOff: false, evOff: false,
  text: false, photo: false, sirenMsg: false, sirenOffMsg: false, clip: false,
  draft: '', sent: false, reply: false, clock: '21:27:46', uptime: '6 phút',
}

const poster: S = { ...initial, person: true, pir: true, siren: true, evAlert: true, evSiren: true, text: true, photo: true, sirenMsg: true, clock: '21:27:59' }

async function script(a: Act<S>) {
  await a.wait(1500)
  a.mark('motion')
  await a.set({ person: true, clock: '21:27:50' })
  await a.wait(500)
  await a.set({ pir: true, evAlert: true })
  await a.wait(700)
  a.mark('siren')
  await a.set({ siren: true, evSiren: true, clock: '21:27:51' })
  await a.wait(600)
  a.mark('text')
  await a.set({ text: true })
  await a.wait(1400)
  a.mark('photo')
  await a.set({ photo: true, clock: '21:27:59' })
  await a.wait(1000)
  await a.set({ sirenMsg: true })
  await a.wait(1600)
  a.mark('siren-off')
  await a.set({ person: false, pir: false, siren: false, evSirenOff: true, sirenOffMsg: true, clock: '21:28:21' })
  await a.wait(1800)
  a.mark('clip')
  await a.set({ clip: true, clock: '21:30:23', uptime: '9 phút' })
  await a.wait(2400)
  a.mark('disarm')
  await a.type('draft', CMD, { interval: 90 })
  await a.wait(200)
  await a.click({ at: 'send', x: 0.5, y: 0.5 })
  await a.set({ sent: true, draft: '', clock: '21:49:33', uptime: '28 phút' })
  await a.wait(800)
  a.mark('off')
  await a.set({ reply: true, armed: false, evOff: true })
  await a.wait(3000)
  a.mark('done')
}

export default function Esp32Cam() {
  return (
    <Stage<S>
      width={1172}
      height={694}
      compact={{ below: 900, width: 358, height: 717 }}
      theme="dark"
      initial={initial}
      poster={poster}
      script={script}
      play="once"
      cursor={{ at: { wide: { x: 1070, y: 660 }, compact: { x: 310, y: 702 } }, style: 'touch' }}
      className="tg ec"
    >
      {(s, _rect, layout) => (
        <>
          {layout === 'wide' && <Dashboard s={s} />}
          <Telegram s={s} width={layout === 'wide' ? 300 : 326} />
          {layout === 'compact' && <Status s={s} />}
        </>
      )}
    </Stage>
  )
}

// Phone width: the dashboard's own header and the two cells the story turns on
function Status({ s }: { s: S }) {
  return (
    <div className="ec-status">
      <span className="ec-mode" data-on={s.armed || undefined}>{s.armed ? 'ĐÃ BẬT BÁO ĐỘNG' : 'Đã tắt báo động'}</span>
      <b data-tone={s.siren ? 'bad' : 'ok'}>{s.siren ? 'ĐANG HÚ' : 'Còi tắt'}</b>
    </div>
  )
}

function Dashboard({ s }: { s: S }) {
  return (
    <Window url="192.168.88.203" className="ec-win">
      <div className="ec-page">
        <header className="ec-top">
          <div className="ec-h1">Camera an ninh</div>
          <span className="ec-mode" data-on={s.armed || undefined}>{s.armed ? 'ĐÃ BẬT BÁO ĐỘNG' : 'Đã tắt báo động'}</span>
          <span className="ec-clock">2026-11-02 {s.clock}</span>
        </header>
        <div className="ec-main">
          <section>
            <div className="ec-video">
              <img src={EMPTY} alt="" />
              <img src={PERSON} alt="" data-on={s.person || undefined} />
            </div>
            <div className="ec-grid">
              <Cell k="Chuyển động" v={s.pir ? 'CÓ' : 'không'} tone={s.pir ? 'bad' : 'ok'} />
              <Cell k="Siêu âm" v="71 cm" />
              <Cell k="Còi" v={s.siren ? 'ĐANG HÚ' : 'tắt'} tone={s.siren ? 'bad' : 'ok'} />
              <Cell k="Cảm biến UNO" v="tốt" tone="ok" />
              <Cell k="NodeMCU" v="tốt" tone="ok" />
              <Cell k="Thẻ SD" v="tốt" tone="ok" />
              <Cell k="WiFi" v="-56 dBm" />
              <Cell k="Chạy được" v={s.uptime} />
            </div>
            <p className="ec-links"><u>Chụp ảnh</u> · <u>Toàn bộ lịch sử</u></p>
          </section>
          <section>
            <div className="ec-h2">Hoạt động</div>
            <div className="ec-feed">
              <Collapse open={s.evOff} reveal="drop"><Ev kind="sys" t="Đã TẮT báo động" at="21:49:33" /></Collapse>
              <Collapse open={s.evSirenOff} reveal="drop"><Ev kind="sys" t="Còi đã tắt" at="21:28:21" /></Collapse>
              <Collapse open={s.evSiren} reveal="drop"><Ev kind="sys" t="Còi đang hú" at="21:27:51" /></Collapse>
              <Collapse open={s.evAlert} reveal="drop"><Ev kind="alert" t="Phát hiện chuyển động (PIR)" at="21:27:50" photo /></Collapse>
              <Ev kind="sys" t="Đã BẬT báo động" at="21:25:19" />
              <Ev t="Phát hiện chuyển động (PIR)" at="21:22:21" />
              <Ev kind="sys" t="NodeMCU đã kết nối" at="uptime+3s" raw />
              <Ev t="Có người đi ra" at="21:05:46" photo />
              <Ev t="Có người đi vào" at="21:05:31" photo />
            </div>
          </section>
        </div>
      </div>
    </Window>
  )
}

function Cell({ k, v, tone }: { k: string; v: string; tone?: 'ok' | 'bad' }) {
  return (
    <div className="ec-cell">
      <small>{k}</small>
      <b data-tone={tone}>{v}</b>
    </div>
  )
}

function Ev({ t, at, kind, photo, raw }: { t: string; at: string; kind?: 'sys' | 'alert'; photo?: boolean; raw?: boolean }) {
  return (
    <div className="ec-ev" data-kind={kind}>
      <i />
      <div><span>{t}</span><time>{raw ? at : `2026-11-02 ${at}`}</time></div>
      {photo ? <u>ảnh</u> : <em />}
    </div>
  )
}

function Telegram({ s, width }: { s: S; width: number }) {
  return (
    <Phone width={width} time={s.clock.slice(0, 5)} className="tg-phone ec-phone">
      <div className="tg-paper" aria-hidden />
      <header className="tg-head">
        <span className="tg-glass tg-back"><Back /></span>
        <span className="tg-glass tg-title">
          <span className="tg-name">ESP32 Security Cam</span>
          <span className="tg-status">bot</span>
        </span>
        <Avatar name="E" size={48} className="tg-avatar" style={{ background: 'linear-gradient(#6cb8f0, #3e88f7)' }} />
      </header>
      <Thread className="tg-thread">
        <Stamp className="tg-date ec-date" data-off={s.photo || undefined}>Hôm nay</Stamp>
        <Msg time="21:25">🛡 Đã BẬT báo động — 2026-11-02 21:25:19</Msg>
        {s.text && <Msg time="21:27">{ALERT}</Msg>}
        {s.photo && (
          <Bubble from="them" className="tg-photo ec-media">
            <img className="tg-photo__img" src={PERSON} alt="" />
            <span className="ec-caption">{ALERT}<Meta time="21:27" /></span>
          </Bubble>
        )}
        {s.sirenMsg && <Msg time="21:28">🔊 Còi đang hú — 2026-11-02 21:27:51</Msg>}
        {s.sirenOffMsg && <Msg time="21:28">🔇 Còi đã tắt — 2026-11-02 21:28:21</Msg>}
        {s.clip && (
          <Bubble from="them" className="ec-doc">
            <span className="ec-file">
              <span className="ec-file__icon"><ArrowDown size={20} strokeWidth={2.4} /></span>
              <span className="ec-file__who"><b>clip_1793629684.avi</b><small>Video AVI · 10 giây</small></span>
            </span>
            <span className="ec-caption">{ALERT} (clip)<Meta time="21:30" /></span>
          </Bubble>
        )}
        {s.sent && <Bubble from="me" source="draft">{CMD}<Meta time="21:49" /></Bubble>}
        {s.reply && <Msg time="21:49">🔓 Đã gửi lệnh TẮT báo động</Msg>}
        {s.reply && <Msg time="21:49">🔓 Đã TẮT báo động — 2026-11-02 21:49:33</Msg>}
      </Thread>
      <div className="tg-compose">
        <span className="tg-glass tg-field">
          <span className="tg-field__text" data-target="draft">
            {s.draft}
            {s.draft && <i className="tg-caret" />}
          </span>
          <span className="tg-field__ph" data-hide={s.draft ? '' : undefined}>Message</span>
        </span>
        <span className="tg-action">
          <span className="tg-send" data-on={s.draft ? '' : undefined} data-target="send"><Send /></span>
        </span>
      </div>
    </Phone>
  )
}

function Msg({ time, children }: { time: string; children: ReactNode }) {
  return <Bubble from="them">{children}<Meta time={time} /></Bubble>
}

function Meta({ time }: { time: string }) {
  return <span className="tg-meta">{time}</span>
}

function Back() {
  return (
    <svg viewBox="0 0 24 24" width="24" height="24" aria-hidden>
      <path d="M14.5 5 7.5 12l7 7" fill="none" stroke="currentColor" strokeWidth="2.4" strokeLinecap="round" strokeLinejoin="round" />
    </svg>
  )
}

function Send() {
  return (
    <svg viewBox="0 0 24 24" width="22" height="22" aria-hidden>
      <path d="M12 19V5.6M6 11.2 12 5.2l6 6" fill="none" stroke="currentColor" strokeWidth="2.6" strokeLinecap="round" strokeLinejoin="round" />
    </svg>
  )
}
