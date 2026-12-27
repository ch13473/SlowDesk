# SlowDesk 1.0.0-rc4 素材与依赖说明

程序离线使用以下十段录音。各原始文件页均标记为公有领域（Public domain）。保留下列署名及页面，方便按原始条目复核。时长为处理后的素材时长。

|内容|作者及 Wikimedia Commons 文件页|秒|
|---|---|---:|
|雨|[ezwa · Rain (1)](https://commons.wikimedia.org/wiki/File:Rain_%281%29.ogg)|27|
|林鸟|[stephan · Birdsong mild sunny day](https://commons.wikimedia.org/wiki/File:Birdsong_mild_sunny_day.ogg)|29|
|溪水|[Fg2 · Flowing-water-100019](https://commons.wikimedia.org/wiki/File:Flowing-water-100019.ogg)|14.6|
|海浪|[Dsw4 · Waves](https://commons.wikimedia.org/wiki/File:Waves.ogg)|29.7|
|猫呼噜|[Adam Cuerden · Whiskers’ purr](https://commons.wikimedia.org/wiki/File:Whiskers%27_purr.ogg)|7.15|
|翻页|[planish · Turning a page](https://commons.wikimedia.org/wiki/File:Turning_a_page.ogg)|1.47|
|热水入杯|[cori · Boiling water being poured into a mug for tea](https://commons.wikimedia.org/wiki/File:Boiling_water_being_poured_into_a_mug_for_tea.ogg)|3.25|
|果壳轻碎|[stephan · Crunching munching grinding](https://commons.wikimedia.org/wiki/File:Crunching_munching_grinding.ogg)|1.24 / 1.26 / 1.25 / 1.18|
|水花|[gradha · Bathtub water splashes](https://commons.wikimedia.org/wiki/File:Bathtub_water_splashes.ogg)|与水泡混合 0.98|
|水泡|[stephan · Water bubbles chortling](https://commons.wikimedia.org/wiki/File:Water_bubbles_chortling.ogg)|单独 0.26，另用于池塘|

新增四种进食声采用果壳摩擦和碎裂录音做拟音。根据每个动作接触的时刻剪出三小段，重排后分别调整滤波和响度。水花、水泡只取局部，用于池塘、纸船和泡泡。上述三份原始录音的哈希、裁切与混合步骤见 tools/sounds08.py。

SlowDesk 对录音做了截取、滤波、音量调整、限幅及单声道 24 kHz PCM 转换。环境录音和呼噜做交叉淡化，呼噜另做动态处理。翻书和倒水保留一次性动作。前七段原件 SHA-256 与加工步骤见源码 tools/sounds07.py。录音与程序合成的环境层、乐曲和交互提示声混合使用。八首内置乐曲、角色动作和界面由项目制作。背景画的提示词和角色绘制脚本见 art 目录。

程序使用 Windows 系统组件和静态链接的 MSVC 运行库。构建使用 CMake、Ninja、MSVC 和 Windows SDK。美术导出、录音处理与预览制作另用 Node.js、Playwright、Chrome、Python 和 FFmpeg，这些工具不附在便携包内。程序无需下载解码器、访问网络或录制麦克风。

上述录音的公有领域标记仅涉及对应原始文件。本项目尚未指定开源许可证，代码、美术与音乐的权利归相应权利人所有。

六处场景的背景与伙伴设定参考由 GPT 生图辅助制作。RC4 的角色动作和场景互动由项目分层绘制，见 art/stage5 和 art/seasons/rc4、painted.js 与 landmarks.js。
