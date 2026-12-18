import cv2
import numpy as np
import mediapipe as mp
from mediapipe.tasks import python
from mediapipe.tasks.python import vision
import connection
import asyncio
import threading
import time
MODEL_PATH = "hand_landmarker.task"

FINGER_JOINTS = {
    "Thumb": (2, 3, 4),
    "Index": (5, 6, 7),
    "Middle": (9, 10, 11),
    "Ring": (13, 14, 15),
    "Pinky": (17, 18, 19)
}

HAND_CONNECTIONS = [
    (0, 1), (1, 2), (2, 3), (3, 4),
    (0, 5), (5, 6), (6, 7), (7, 8),
    (5, 9), (9, 10), (10, 11), (11, 12),
    (9, 13), (13, 14), (14, 15), (15, 16),
    (13, 17), (17, 18), (18, 19), (19, 20),
    (0, 17)
]
trans_flag_color=[
            (250, 206, 91),   
            (184, 169, 245),  
            (255, 255, 255),
            (184, 169, 245),
            (250, 206, 91)
        ]
finger_map = {
    "Index":(110,160,
             70,-70),
    "Middle":(90,160,
              70,-70),
    "Ring":(90,160,
            70,-70),
    "Thumb":(120,170,
             70,-70),
}
class LandMarker:
    def __init__(self,hand:connection.Hand=None,async_loop=None,model_path=MODEL_PATH):
        if hand and type(hand)!=connection.Hand:
            raise ValueError("hand type Must be {}".format(connection.Hand))
        if async_loop and type(async_loop)!=asyncio.windows_events.ProactorEventLoop:
            raise ValueError("async_loop type Must be {}".format(asyncio.windows_events.ProactorEventLoop))
        self._async_loop=async_loop
        self._hand=hand
        self._hand_running=False
        self._last_time=0
        base_options = python.BaseOptions(model_asset_path=model_path)
        options = vision.HandLandmarkerOptions(
            base_options=base_options,
            running_mode=vision.RunningMode.VIDEO,   # 视频流模式
            num_hands=1,
            min_hand_detection_confidence=0.5,
            min_hand_presence_confidence=0.5,
            min_tracking_confidence=0.5,
        )

        self.landmarker = vision.HandLandmarker.create_from_options(options)
        
    @staticmethod
    def calculate_angle_3d(a, b, c):
        a = np.array(a, dtype=float)
        b = np.array(b, dtype=float)
        c = np.array(c, dtype=float)
        ba = a - b
        bc = c - b
        norm_ba = np.linalg.norm(ba)
        norm_bc = np.linalg.norm(bc)
        if norm_ba < 1e-8 or norm_bc < 1e-8:
            return 0.0
        cos_angle = np.dot(ba, bc) / (norm_ba * norm_bc)
        cos_angle = np.clip(cos_angle, -1.0, 1.0)
        angle = np.degrees(np.arccos(cos_angle))
        return angle
    @staticmethod
    def draw_landmarks(frame, landmarks, w, h):
        """在帧上绘制手部关键点和骨架"""
        pts = []
        for lm in landmarks:
            x = int(lm.x * w)
            y = int(lm.y * h)
            pts.append((x, y))
            cv2.circle(frame, (x, y), 4, (0, 255, 0), -1)

        for i, j in HAND_CONNECTIONS:
            cv2.line(frame, pts[i], pts[j], (0, 200, 255), 2)

        return pts
    @staticmethod
    def map(val,val_from,val_to,output_from,output_to):
        if val_to == val_from:
            return 0

        result = (val-val_from)/(val_to-val_from)*(output_to-output_from)+output_from
        low = min(output_from, output_to)
        high = max(output_from, output_to)
        return max(low, min(high, result))
    def _run_async(self, coro):
        if self._async_loop:
            future = asyncio.run_coroutine_threadsafe(coro, self._async_loop)
            return future.result() 
        else :
            return asyncio.run(coro)
    def _execute_hand(self,fins:dict):
        if (time.monotonic()-self._last_time)*1000<500:
            return 
        self._hand_running=True
        index=fins.get("Index",0)
        middle=fins.get("Middle",0)
        ring=fins.get("Ring",0)
        thumb=fins.get("Thumb",0)
        fingersdeg=connection.Fingers(
            int(index),int(index*-1),
            int(middle),int(middle*-1),
            int(ring),int(ring*-1),
            int(thumb),int(thumb*-1),
        )
        try:
            self._run_async(self._hand.set_fingers_until_finish(fingersdeg))
        except Exception as p:
            print(f"[Position]手部位置更新失败 Error:{p}")
        else:
            print(f"[Position]手部位置更新成功!当前位置:{fingersdeg}")
        finally:
            self._hand_running=False
        self._last_time = time.monotonic()
    def run(self,camera_id=0):
        cap = cv2.VideoCapture(camera_id)
        if not cap.isOpened():
            print(f"无法打开摄像头 {camera_id}")
            return 0

        cap.set(cv2.CAP_PROP_FRAME_WIDTH, 1024)
        cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 768)

        print("按 q 退出")
        

        # ===================== 主循环 =====================
        while True:
            ret, frame = cap.read()
            if not ret:
                print("读取摄像头帧失败")
                break

            frame = cv2.flip(frame, 1)          # 镜像，符合直觉
            h, w, _ = frame.shape
            rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)

            # 转换为 MediaPipe Image
            mp_image = mp.Image(image_format=mp.ImageFormat.SRGB, data=rgb)
            timestamp_ms=int(time.monotonic() * 1000)
    
            result = self.landmarker.detect_for_video(mp_image, timestamp_ms)
            if result.hand_landmarks and result.hand_world_landmarks:
                for idx, hand_landmarks in enumerate(result.hand_landmarks):
                    pts_2d = self.draw_landmarks(frame, hand_landmarks, w, h)

                    world_landmarks = result.hand_world_landmarks[idx]
                    pts_3d = [(lm.x, lm.y, lm.z) for lm in world_landmarks]

                    text_y_offset = 1
                    hand_angles_output={}
                    for finger_name, (idx_a, idx_b, idx_c) in FINGER_JOINTS.items():
                        angle = self.calculate_angle_3d(pts_3d[idx_a], pts_3d[idx_b], pts_3d[idx_c])
                        finger_map_val=finger_map.get(finger_name)
                        if finger_map_val:
                            output_angle=self.map(*((angle,) + tuple(finger_map_val)))
                            hand_angles_output[finger_name]=output_angle
                        a = pts_2d[idx_a]
                        b = pts_2d[idx_b]
                        c = pts_2d[idx_c]

                        cv2.circle(frame, a, 7, (255, 0, 0), -1)    # A点（蓝色）
                        cv2.circle(frame, b, 8, (0, 0, 255), -1)    # B顶点（红色）
                        cv2.circle(frame, c, 7, (255, 0, 255), -1)  # C点（紫色）

                        display_text = f"{finger_name}: {angle:.1f}deg"
                        cv2.putText(
                            frame,
                            display_text,
                            (20, text_y_offset*30),
                            cv2.FONT_HERSHEY_SIMPLEX,
                            0.7,
                            trans_flag_color[text_y_offset-1],
                            2,
                            cv2.LINE_AA,
                        )
                        text_y_offset +=1
                    if self._hand and (not self._hand_running):
                        threading.Thread(target=lambda:self._execute_hand(hand_angles_output)).start()
            cv2.imshow("Hand Landmarker 3D - yizixi", frame)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break
        #self.landmarker.close()
        cap.release()
        cv2.destroyAllWindows()
        return 1
if __name__=="__main__":
    test=LandMarker()
    test.run()


