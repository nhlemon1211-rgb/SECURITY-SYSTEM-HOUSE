import { useState } from 'react'
import { createRoot } from 'react-dom/client'
import Esp32Cam from './index'
import './page.css'

function Page() {
  const [run, setRun] = useState(0)
  return (
    <>
      <header className="pg-head">
        <div>
          <h1>ESP32 Security Cam</h1>
          <p>Khi có người vào lúc đang bật báo động: còi hú, dashboard cập nhật, Telegram nhận tin, ảnh và clip.</p>
        </div>
        <button id="replay" type="button" onClick={() => setRun(n => n + 1)}>Xem lại</button>
      </header>
      <p className="pg-note"><b>Dựng từ test thật</b> Ảnh, giờ, số đo và độ trễ lấy từ log lần test firmware ngày 2026-11-02, phát nhanh hơn thực tế. Riêng dòng "Có người đi vào" là minh hoạ: ra/vào chưa qua test đầy đủ.</p>
      <div className="pg-stage"><Esp32Cam key={run} /></div>
      <footer className="pg-foot">Ảnh: chính camera ESP32-CAM của hệ thống. Dựng bằng Stageshow.</footer>
    </>
  )
}

createRoot(document.getElementById('root')!).render(<Page />)
