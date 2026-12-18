from ultralytics import YOLO
import cv2
import time
import connection
import asyncio
r_text={
      "fist":["石头",0],
      "peace inverted":["剪子",1],
      "peace":["剪子",1],
      "palm":["布",2],
}
MODEL_PATH="./models/gestures.pt"
# 开启外接摄像头
class PSR_Test:
    def __init__(self,hand:connection.Hand=None,async_loop=None,model_path=MODEL_PATH):
        self.model = YOLO(model_path)  # 用你训练好的手势模型
        self._async_loop=async_loop
        self._hand=hand
    def _run_async(self, coro):
        if self._async_loop:
                future = asyncio.run_coroutine_threadsafe(coro, self._async_loop)
                return future.result() 
        else :
                return asyncio.run(coro)
        
cap = cv2.VideoCapture(0)

cap.set(cv2.CAP_PROP_FPS, 120)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 1024)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 768)
prev_time = time.time()
while cap.isOpened():
        success, frame = cap.read()
        if not success:
            continue
        results = model(frame, verbose=False ,device='cpu')
        boxes = results[0].boxes
        annotated = results[0].plot() 
        for box in results[0].boxes:
            cls_id = int(box.cls[0])
            label = model.names[cls_id]          # 类别名
            conf = float(box.conf[0])
            xyxy = box.xyxy[0].tolist()          # [x1, y1, x2, y2]
            lab_reg=r_text.get(label)
            print(xyxy[0:2])
            if lab_reg:
              cv2.putText(annotated, f"{lab_reg[0]}", [int(a) for a in xyxy[0:2]],
                                  cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 2)
        curr_time = time.time()
        fps = 1 / (curr_time - prev_time) if curr_time != prev_time else 0
        prev_time = curr_time
        cv2.putText(annotated, f"FPS: {int(fps)}", (10, 20),
                    cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 2)
        cv2.imshow("yolotest - yizixi", annotated)
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

cap.release() # 关闭笔记本内置摄像头
cv2.destroyAllWindows() # 销毁显示摄像头视频的窗口
