# 몰티즈랑 리트리버

Windows 바탕화면에서 몰티즈와 리트리버가 알아서 산책하고, 친구에게 놀이를 청하고, 나란히 졸기도 하는 비공식 팬 프로젝트입니다. 강아지들만 화면에 떠 있어 평소처럼 컴퓨터를 쓰면서 지켜볼 수 있어요.

**[Windows용 다운로드 · x64](https://github.com/Malko-opensource/maltese-app/releases/latest/download/MaltesePals-Windows.zip)**　·　[36초 미리보기 영상](https://github.com/Malko-opensource/maltese-app/releases/download/v1.2.0/watch.mp4)　·　[소리 비교 페이지 받기](https://github.com/Malko-opensource/maltese-app/releases/download/v1.2.0/listen.html)　·　[릴리스 전체 보기](https://github.com/Malko-opensource/maltese-app/releases)

![몰티즈와 리트리버가 나란히 앉아 앞발을 든 모습](preview/portrait.png)

혼자 땅을 파던 친구를 불러 보면 바로 달려올 때도 있고, 잠깐 고민하다가 코를 땅에 대고 산책을 제안할 때도 있습니다. 내키지 않는 친구에게는 시간을 줍니다. 나중에는 그 친구가 먼저 놀자고 다가올 수 있습니다.

## 바로 시작하기

Windows 10·11 x64에서 [MaltesePals-Windows.zip](https://github.com/Malko-opensource/maltese-app/releases/latest/download/MaltesePals-Windows.zip)을 내려받고 압축을 푼 뒤 **`MaltesePals.exe`**를 실행하세요. 설치 없이 오프라인으로 실행됩니다. 직접 빌드하려면 [소스 빌드 안내](#소스로-빌드하기)를 참고하세요.

- **강아지에게 마우스를 가까이** 가져가거나 클릭해 보세요. 두 번 클릭하면 함께 놀고, 드래그하면 들어 옮길 수 있습니다.
- **강아지를 우클릭**하면 꾸미기, 놀아 주기, 설정이 열립니다. 둘에게 서로 다른 머리 장식과 목 장식을 골라 줄 수 있습니다.
- **강아지를 우클릭 → 설정 → 소리 느낌**에서 ‘말랑하게’와 ‘자연스럽게’를 고를 수 있습니다. 처음에는 ‘말랑하게’로 시작합니다. 소리를 켜 둔 상태로 선택하면 발소리를 한 번 들려줍니다.
- **소리 크기**는 끄기, 작게, 보통, 크게 중 고르세요. 처음 음량은 작게입니다. 트레이 아이콘을 우클릭해서 바로 끄거나 이전 크기로 켤 수도 있습니다.
- **조용히 구경하고 싶을 때** 설정에서 활동량을 차분하게 바꾸거나 감정 효과를 꺼 보세요. 클릭 통과를 켜면 강아지 뒤의 문서를 바로 클릭할 수 있습니다.
- **작업 표시줄 알림 영역**의 강아지 아이콘을 우클릭하면 클릭 통과 해제, 숨기기, 일시 정지, 종료를 할 수 있습니다. 모니터가 둘 이상이면 다른 모니터로 보낼 수 있습니다.

강아지는 걸을 때 항상 네 발을 씁니다. ‘놀아 주기’에서 ‘두 발 인사’를 직접 선택하면 제자리에서 몸을 일으켜 양팔을 벌렸다가 다시 앉습니다.

## 앱이 보이지 않을 때

1. 알림 영역의 숨겨진 아이콘을 펼쳐 보세요. 실행 파일을 한 번 더 열면 중복 실행 없이 메뉴를 불러옵니다.
2. 전체 화면 앱을 닫거나 최소화해 보세요. 전체 화면과 화면 잠금 중에는 강아지도 쉽니다.
3. 앱이 보이지만 누를 수 없다면 트레이 메뉴에서 클릭 통과를 해제하세요. 설정 창에서 Tab, 방향키, Enter, Esc도 사용할 수 있습니다.
4. 초기 상태로 돌아가려면 앱을 정상 종료한 뒤 `%LOCALAPPDATA%\MalteseRetriever\preferences.ini` 이름을 `preferences.old`로 바꿔 보세요. 원래 이름으로 되돌리면 복구할 수 있습니다.

‘말랑하게’에서는 걸을 때 가볍게 터지는 소리가 나고 꾸벅 졸거나 놀라면 짧은 효과음이 들립니다. ‘자연스럽게’에서는 실제 두 견종의 목소리와 바닥에 닿는 발톱 소리가 들립니다. 모든 효과음은 앱에 들어 있습니다. 강아지에 따라 목소리가 다르며 위치에 따라 소리가 들리는 방향이 조금씩 달라집니다. 멈추거나 숨길 때, 화면이 잠기거나 전체 화면 앱이 감지될 때는 소리도 멈춥니다. 오디오 장치가 없어도 강아지들은 계속 놉니다.

소리 느낌과 음량, 음소거를 포함한 설정과 옷차림은 변경할 때, 두 강아지의 감정과 친밀도는 정상 종료할 때 이 PC에 저장합니다. 꺼 둔 시간은 흐르지 않습니다. 포인터 위치나 행동 이력은 저장하지 않습니다. 숨김, 일시 정지, 클릭 통과는 다음 실행 때 해제됩니다.

## 미리 보기와 블렌더

- [소리 비교 페이지](https://github.com/Malko-opensource/maltese-app/releases/download/v1.2.0/listen.html)를 내려받아 브라우저로 열면 같은 28초 영상에서 소리를 바꾸고 여섯 가지 실제 녹음을 들을 수 있습니다. 소스에 있는 `preview/listen.html`도 같은 파일입니다. [소리 연구와 출처](docs/소리연구.md)에서 참고 영상 네 편의 시각별 관찰과 녹음 정보를 확인할 수 있습니다. 아래 명령으로 동영상과 비교 페이지를 다시 만들 수 있습니다.
- [친구에게 놀이를 청하는 여섯 장면](https://github.com/Malko-opensource/maltese-app/releases/download/v1.2.0/playmates.mp4)에서 같은 제안에 대한 두 마리의 반응과 소리를 살펴볼 수 있습니다. 시작할 때의 기분과 하던 일을 다르게 설정한 짧은 장면 모음입니다.
- [바탕화면에서 노는 모습](https://github.com/Malko-opensource/maltese-app/releases/download/v1.2.0/watch.mp4)은 클릭 없이 앱을 36초간 돌린 영상입니다. 배경은 영상에만 들어갑니다. [함께 노는 모습](https://github.com/Malko-opensource/maltese-app/releases/download/v1.2.0/together.mp4)과 [두 발 인사](https://github.com/Malko-opensource/maltese-app/releases/download/v1.2.0/rise.mp4)도 볼 수 있습니다.
- [옷장](preview/outfits.png) · [설정](preview/settings.png) · [다양한 장식](preview/wardrobe.png)
- [블렌더 원본](art/Maltese-Retriever.blend)에는 서로 다른 체형을 가진 두 장면이 있습니다. 첫 장면은 432프레임, 두 번째는 222프레임입니다. 각각 초당 30프레임입니다. 타임라인의 마커에서 표정과 자세를 살펴보세요.
- [제작 노트](docs/제작노트.md)에서 리그, 재질, 동작과 검증 방법을 설명합니다. 캐릭터 디자인은 [Maltese의 스티커](https://store.line.me/stickershop/product/24856130/ko)와 [애니메이션](https://www.bilibili.com/video/BV1ng7C6TEpc/)을 참고했습니다.

## 소스로 빌드하기

이 프로젝트는 Windows x64와 MinGW-w64 계열 GCC로 빌드합니다. 검증 환경은 GCC 16.2, Blender 5.2.2 LTS, Python 3.12입니다. 일반 빌드에서는 동봉한 `assets/pups.mesh`, `assets/sounds/*.wav`와 아이콘을 사용합니다. 블렌더와 파이썬은 일반 실행과 일반 빌드에 필요하지 않습니다.

```powershell
.\build.ps1
.\MaltesePals.exe
```

`g++.exe`와 `windres.exe`를 PATH에 둡니다. 빌드 스크립트가 Windows의 D3DCompiler로 셰이더를 컴파일하고 리소스에 묶은 뒤, 실행 파일의 비표시 검사를 수행합니다. 이미 실행 중인 파일을 유지하면서 새로 빌드하려면 `-OutputFile build/PalsTest.exe`를 지정하세요.

### 모델을 다시 만들고 검사하기

프로젝트 최상위 폴더에서 실행합니다. 첫 명령은 블렌더 스크립트를 바탕으로 `art/Maltese-Retriever.blend`와 `assets/pups.mesh`를 다시 씁니다. 블렌더에서 직접 수정한 원본은 먼저 다른 이름으로 저장하세요.

```powershell
.\tools\model.ps1 -Blender "C:\경로\blender.exe" -Check -Portraits
.\build.ps1 -Verify -RefreshIcon -PreviewTools
.\tools\previews.ps1 -FFmpeg "C:\경로\ffmpeg.exe" -Encoder libopenh264
python .\tools\listen.py "C:\경로\ffmpeg.exe"
python .\tools\package.py
```

- `-Check`는 저장한 블렌더 파일을 다시 열고 모든 프레임의 카메라 경계와 높이를 검사합니다. `-Portraits`는 Cycles로 PNG 네 장을 만듭니다.
- `-Verify`는 움직임, 제안과 응답, 공의 궤적, 소리, 저장 복원, 메뉴 클릭 영역, 접지, 그래픽 처리 시간을 검사합니다. 오디오 출력 장치가 있으면 음량 0으로 재생 경로를 확인합니다. 결과물은 `build`에 생기며 일반 앱은 이 폴더를 읽지 않습니다.
- `-PreviewTools`는 실제 셰이더로 미리 보기를 그리는 도구를 만듭니다. 동영상 제작에는 AAC 인코더가 있는 FFmpeg와 Python이 필요합니다. 영상과 소리를 같은 시뮬레이션에서 얻으므로 화면이나 마이크를 녹음하지 않습니다. 설치한 인코더에 따라 `-Encoder libx264`도 사용할 수 있습니다.
- `tools/listen.py`는 두 비교 영상의 스테레오 트랙과 실제 녹음을 한 파일에 넣습니다. FFmpeg에 libvpx-vp9 인코더가 필요하며, 앱 빌드에는 필요하지 않습니다.
- `tools/package.py`는 배포용과 개발용 압축본을 구분해 만들고 실행 파일과 압축 내용을 검사합니다. 외부 전송은 하지 않습니다.

