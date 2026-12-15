# tools — firmware chẩn đoán dây

- `linkdiag_cam` (ESP32-CAM) + `linkdiag_node` (NodeMCU): mỗi bên đảo chân TX (IO12 mỗi 1.5s / P17 mỗi 1s), đọc chân RX
  (IO13 / P16) 2 lần với pull-up và pull-down. `pu=1 pd=0 (HO)` = dây hở; `pu=pd` đổi theo nhịp bên kia = dây thông.
- Nạp: `cd tools/linkdiag_cam && pio run -t upload --upload-port <port>` (đọc MAC trước để chắc đúng board).
