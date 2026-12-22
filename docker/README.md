<!-- Copyright (C) Zeal Ollama contributors -->
<!-- SPDX-License-Identifier: GPL-3.0-or-later -->

# Zeal Ollama 本地开发与验收

在仓库根目录执行以下命令。开发镜像按 Linux amd64 和 UID 1000 配置。
宿主机使用 Git、Docker Engine 和 Docker Compose，编译、图形桌面、测试和推理在容器中进行。

## 第一次启动

```bash
docker compose build zeal-dev
docker compose up -d zeal-dev ollama
docker compose exec -T ollama sh -c 'until ollama list >/dev/null 2>&1; do sleep 1; done; ollama pull qwen3:4b'
docker compose exec -T zeal-dev python3 docker/smoke.py
docker compose run --rm --no-deps zeal-test
docker compose exec -T zeal-dev python3 docker/sample.py
docker compose exec -d zeal-dev build/testing/zeal VectorSize
```

打开 [本机桌面](http://127.0.0.1:6080/vnc.html?autoconnect=1&resize=scale)。
noVNC 没有额外密码，只绑定到本机回环地址。不要把它暴露到公网。
示例脚本写入容器专用数据卷的 TranslationDemo.docset，重复执行会更新该示例。
Zeal 运行中新增示例后，退出应用并重新启动。模型和桌面数据分别保存在 models 和 desktop 卷。
停止服务使用 `docker compose down`，再次使用时运行 `docker compose up -d` 和上面的 Zeal 启动命令。

## 操作

- 在文档中选择一段英文，右键单击 **Translate Selection with Ollama**。关闭弹窗会取消请求。
- 右键单击文档空白处，选择 **Translate Page with Ollama**。再次右键可取消翻译或选择 **Show Original Page** 还原。
- 在 **Ctrl+, → Ollama** 中填写服务器根地址、模型名。Compose 默认使用 `http://ollama:11434` 和 `qwen3:4b`。
  首次读取时使用环境变量 OLLAMA_URL 与 OLLAMA_MODEL，保存过的偏好优先。TranslateGemma 使用英译简中提示词并接收纯文本，其他模型需支持 Ollama JSON 结构化输出。
- Ollama 请求遵循 **Preferences → Network** 的代理设置。使用 SOCKS5 时填写可从 Zeal 所在环境访问的代理地址和端口。
  普通 Compose 容器里的 127.0.0.1 指向容器自身。在宿主机直接运行 Arch 安装包时可使用本机代理。
- 仅在手动触发时向指定服务器发送所选文字或页面段落。只填写可信地址。
  默认不向宿主机发布推理端口。原文哈希与译文保存在容器的
  `~/.cache/Zeal/Zeal/translations.sqlite`，译文为明文，按服务器、模型和请求内容区分。
- 整页翻译按顺序处理可见的英文标题、段落、列表和表格等常见节点。独立代码块不参与翻译，
  行内代码随段落提供给模型，原文节点保留。超出 8000 个字符的单段跳过，可分段划词。
  动态加载的内容需还原后重新翻译。连接阶段最多等待 10 秒，每次请求总时限 120 秒。

## 测试和打包

```bash
docker compose run --rm --no-deps zeal-test
docker compose exec -T zeal-dev python3 docker/smoke.py
docker compose run --rm --no-deps zeal-test bash docker/package.sh
```

测试服务使用 Xvfb 和 `just test`。Qt Test 内置临时 HTTP 服务，不需要真实模型。
smoke.py 单独检查 noVNC 握手和真实模型输出。打包使用 release 预设和 CPack。
输出为 `build/release/zeal-ollama-amd64.deb`，目标 Ubuntu 24.04 amd64，与发行版 zeal 包冲突。
包中不包含模型和 Ollama 服务。宿主机保持不变，使用以下命令检查安装。

```bash
docker run --rm --network none --user root \
  -v "$PWD/build/release/zeal-ollama-amd64.deb:/tmp/zeal.deb:ro" \
  zeal-ollama-dev bash -ec 'dpkg -i /tmp/zeal.deb && runuser -u ubuntu -- xvfb-run -a zeal --version'
```

## 本轮验收

基线为 f02072f8。截图与日志在本机 build/evidence 中，随构建目录忽略。

| 阶段 | 实测结果 | 记录 |
| --- | --- | --- |
| 01 | 原版编译启动，10/10 通过 | baseline.log、01.png |
| 02 | noVNC 返回 RFB 3.8，桌面 1366×850 | smoke.log |
| 03 | qwen3:4b 返回「返回容器中的元素数量。」 | 03-schema.json、smoke.log |
| 04 | 测试 Docset 右键选中整句，弹窗显示译文 | menu.png、04-result.png |
| 05 | 修改服务地址和模型名，重启后保留，随后恢复默认值 | 05.png、05-restart.png |
| 06 | 标题及两段正文出现译文，代码块保留，能还原 | 06.png、original.png |
| 07 | 暂停 Ollama 后还原再翻译，两张截图像素差为零，随后恢复服务 | 07-offline.png |
| 08 | 容器内 12/12 通过，包括超时、取消、错误响应、缓存、页面选择和还原 | 08.log |
| 09 | 本地 DEB 安装后显示版本号并打开新标签页 | 09.log、09-install.log、final.png |
