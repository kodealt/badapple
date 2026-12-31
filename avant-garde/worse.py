import numpy
import cv2
import os

MAX_WIDTH = 128
MAX_HEIGHT = 64

MAX_FPS = 24

vp = r"./horribleapple.mp4"

cap = cv2.VideoCapture(vp)


if not cap.isOpened():
    print("err opening file")
    exit()

srcFPS = cap.get(cv2.CAP_PROP_FPS)
frame_interval = 1000 / MAX_FPS

next_FT = 0

wardrobe = open("holymemoryloss.bin", "wb") # write binary

def sameArr(a, s) -> bool:
    return len(a) == len(s) and a == s

def inverseArr(arr) -> list[bytes]:
    

FRAMECOUNT = 0

while True:
    
    ret, frame = cap.read()
    
    if not ret:
        break

    timestamp = cap.get(cv2.CAP_PROP_POS_MSEC)
    
    if timestamp < next_FT:
        continue
    
    next_FT += frame_interval

    FRAMECOUNT += 1

    frame = cv2.resize(frame, (MAX_WIDTH, MAX_HEIGHT))
    frame = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
    tmpFrame = ""
    for row in frame:
        tmpRow = ""
        i = 0
        on = False
        for px in row:
            if px > 127:
                if not on:
                    on = True
                    tmpRow += f"{i} "
            else:
                if on:
                    tmpRow += f"{i} "
                    on = False

            i += 1
        if len(tmpRow.split()) % 2 != 0:
            tmpRow += f"{i} "

        tmpRow += "\n"
        tmpFrame += tmpRow
    
    INVERSE_LAST_FRAME = b"\xf0" 
    EMPTY_FRAME        = b"\xf1" 
    FULL_FRAME         = b"\xf2" 
    REPEAT_FRAME       = b"\xf3" 
    LAST_FRAME         = b"\xf4"

    INVERSE_LAST_ROW   = b"\xf5" 
    EMPTY_ROW          = b"\xf6" 
    FULL_ROW           = b"\xf7" 
    REPEAT_ROW         = b"\xf8" 
    LAST_ROW           = b"\xf9" 
    NEW_ROW            = b"\xfa" 
    SHIFT_RIGHT        = b"\xfb" 
    SHIFT_LEFT         = b"\xfc" 



    # first pass for each row,
    # then pass for frame

    lastRow = None
    currentRow: list[bytes] = []

    FULL_ROW_ARR  = [[FULL_ROW] for _ in range(MAX_HEIGHT)]
    EMPTY_ROW_ARR = [[EMPTY_ROW] for _ in range(MAX_HEIGHT)]
    
    lastFrame = None
    currentFrame = []

    for row in tmpFrame.splitlines():
        currentRow = []
        if len(row) == 0:
            currentRow.append(EMPTYROW)
            lastRow = currentRow
            currentFrame.append(currentRow)
            continue

        for n in row.split():
            currentRow.append(int(n).to_bytes(1, "big"))

        if lastRow is not None and sameArr(lastRow, currentRow):
            lastRow = currentRow
            currentRow = [LASTROW]
            currentFrame.append(currentRow)
            continue

        if len(currentRow) == 2 and currentRow[0] == b'\x00' and currentRow[1] == b'\x80':
            currentRow = [FULLROW]
            # lastRow = currentRow
            currentFrame.append(currentRow)
            continue
       
        lastRow = currentRow
        currentFrame.append(currentRow)

    if lastFrame is not None and sameArr(lastFrame, currentFrame):
        lastFrame = currentFrame
        currentFrame = [[LASTFRAME]]

    else:
        lastFrame = currentFrame
        if sameArr(currentFrame, FULL_ROW_ARR):
            currentFrame = [[FULLFRAME]]
        elif sameArr(currentFrame, EMPTY_ROW_ARR):
            currentFrame = [[EMPTYFRAME]]
        
    
    for row in currentFrame:
        for px in row:
            wardrobe.write(px)

    print(FRAMECOUNT)

wardrobe.close()
print(f"AVG BYTE/FRAME: {os.path.getsize('./holymemoryloss.txt')/FRAMECOUNT}")

