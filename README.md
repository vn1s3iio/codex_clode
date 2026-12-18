# 电机控制学习笔记

[全部笔记总览](notes/00-overview/README.md) · [01 SVPWM 图解与公式](notes/01-svpwm/README.md) · [02 Clarke 变换](notes/02-clarke/README.md) · [03 开环实机调试](notes/03-class7-debug/README.md)

## 复用笔记 Skill

将 [study-notes](.agents/skills/study-notes/SKILL.md) 所在的整个文件夹复制到其他项目的 `.agents/skills/`，或放到个人目录 `~/.agents/skills/` 供多个项目使用。

在支持该 Skill 的 Codex 会话中输入「$study-notes 把今天学到的内容整理成图文笔记，更新总览」。

## Windows 自动上传

在已经成功上传过项目的电脑上，关闭旧的同步窗口，下载并双击 [enable-sync.cmd](tools/enable-sync.cmd)。它会更新 `D:\codex_clode` 并注册任务。看到 `Sync succeeded` 就可以关闭窗口。

登录 Windows 后立即检查一次，之后每 5 分钟检查 `D:\xiaobaiFOC`。新增、修改和删除都会同步到 GitHub 的 `main`，没有变化就不提交。远端项目被其他人修改时会暂停上传，避免覆盖。

- 最新日志在 `D:\codex_clode\.git\xiaobai-sync.log`。
- 要暂停或恢复，在任务计划程序库里禁用或启用 `XiaobaiFOC-GitHub-Sync`。
