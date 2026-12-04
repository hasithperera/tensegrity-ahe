
import numpy as np
import cv2 



if __name__=='__main__':
    print('main')
    video_path = "/home/hasith/Videos/Tensegrity/data.mp4"


    cap = cv2.VideoCapture(video_path)



    if not cap.isOpened():
        raise RuntimeError(f"Could not open video: {video_path}")


    fps = cap.get(cv2.CAP_PROP_FPS)
    width = int(cap.get(cv2.CAP_PROP_FRAME_WIDTH))
    height = int(cap.get(cv2.CAP_PROP_FRAME_HEIGHT))

    fourcc = cv2.VideoWriter_fourcc(*"mp4v")
    writer = cv2.VideoWriter('./cv_out.mp4', fourcc, fps, (width, height))

    cap.set(cv2.CAP_PROP_POS_FRAMES, 2700)
    ret, frame = cap.read()
    i = 0 

    lower = np.array([4, 110, 110], dtype=np.uint8)
    upper = np.array([7, 255, 255], dtype=np.uint8)

    while True:
    # ret is False when there are no more frames
        ret, frame = cap.read()
        # print(i)
        # i = i + 1
        hsv_frame = cv2.cvtColor(frame, cv2.COLOR_BGR2HSV)
        mask_orange = cv2.inRange(hsv_frame[:,:,0], 4, 7)

        mask_orange = cv2.inRange(hsv_frame, lower, upper)

        kernel = np.ones((8, 5), dtype=np.uint8)
        cleaned_mask = cv2.morphologyEx(mask_orange, cv2.MORPH_CLOSE, kernel)


        contours, _ = cv2.findContours(cleaned_mask, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)       
        result = frame.copy()

        for contour in contours:
            # Ignore small regions that may be noise
            if cv2.contourArea(contour) < 100:
                continue

            x, y, width, height = cv2.boundingRect(contour)

            cv2.rectangle(
                result,
                (x, y),
                (x + width - 1, y + height - 1),
                (0, 255, 0),  # Green in BGR
                2             # Line thickness
            )

        # cleaned_mask = cv2.morphologyEx(cleaned_mask, cv2.MORPH_OPEN, kernel)
        


        
        cv2.imshow("Bounding boxes", result)
        writer.write(result)
        # cv2.imshow("First frame", hsv_frame)
        #cv2.imshow("HSV", hsv_frame[:,:,0] )
        cv2.imshow("mask-orng", cleaned_mask )

        if not ret:
            break

        if cv2.waitKey(25) & 0xFF == ord("q"):
            break
    # if ret:
    #     cv2.imshow("First frame", frame)
    #     cv2.imshow("HSV", hsv_frame[:,:,0] )
    #     cv2.imshow("mask-orng", mask_orange )

    cv2.waitKey(0)  # Wait until a key is pressed
    cv2.destroyAllWindows()
    writer.release()

    #     if not ret:
    #         break

    #     cv2.imshow("Video", frame)

    #     # Press q to stop playback
    #     if cv2.waitKey(25) & 0xFF == ord("q"):
    #         breakmask_orang

    # cap.release()
    # cv2.destroyAllWindows()
