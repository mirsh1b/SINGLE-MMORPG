package main

import (
	"context"
	"errors"
	"fmt"
	"os"
	"path/filepath"
	"runtime"
	"sync"
	"time"
)

type View struct {
	LauncherVersion string `json:"launcherVersion"`
	GameVersion     string `json:"gameVersion"`
	GameLatest      string `json:"gameLatest"`
	LauncherLatest  string `json:"launcherLatest"`
	Channel         string `json:"channel"`
	Platform        string `json:"platform"`
	Directory       string `json:"directory"`
	Status          string `json:"status"`
	Detail          string `json:"detail"`
	Stage           string `json:"stage"`
	Progress        int    `json:"progress"`
	Busy            bool   `json:"busy"`
	CanPlay         bool   `json:"canPlay"`
	CanInstall      bool   `json:"canInstall"`
	CanSelfUpdate   bool   `json:"canSelfUpdate"`
	CanVerify       bool   `json:"canVerify"`
	CanCancel       bool   `json:"canCancel"`
	Signed          bool   `json:"signed"`
	Connected       bool   `json:"connected"`
	Checked         string `json:"checked"`
}
type App struct {
	headless bool
	mu       sync.Mutex
	view     View
	game     Installation
	source   Source
	release  Release
	cancel   context.CancelFunc
	quit     func()
}

func newApp(i Installation, s Source, quit func()) *App {
	a := &App{game: i, source: s, quit: quit, view: View{LauncherVersion: launcherVersion, Channel: "stable", Platform: platform(), Directory: i.Root, Status: "Проверяем установку", Detail: "Локальная игра работает без Интернета."}}
	a.refreshInstalled()
	return a
}
func (a *App) state() View { a.mu.Lock(); defer a.mu.Unlock(); return a.view }
func (a *App) refreshInstalled() {
	p, e := a.game.current()
	play := false
	if e == nil {
		play = a.game.verify(p, func(int64, int64) {}) == nil
	}
	a.mu.Lock()
	defer a.mu.Unlock()
	a.view.GameVersion = ""
	if e == nil {
		a.view.GameVersion = p.Version
	}
	a.view.CanPlay = play
	a.view.CanVerify = e == nil && !a.view.Busy
}
func (a *App) progress(stage string, n, d int64) {
	a.mu.Lock()
	defer a.mu.Unlock()
	a.view.Stage = stage
	if d > 0 {
		a.view.Progress = int(100 * n / d)
	} else {
		a.view.Progress = 0
	}
}
func (a *App) run(stage, status string, fn func(context.Context) error) error {
	a.mu.Lock()
	if a.view.Busy {
		a.mu.Unlock()
		return errors.New("уже выполняется операция")
	}
	ctx, cancel := context.WithCancel(context.Background())
	a.cancel = cancel
	a.view.Busy = true
	a.view.CanCancel = true
	a.view.CanVerify = false
	a.view.Stage = stage
	a.view.Status = status
	a.view.Progress = 0
	a.mu.Unlock()
	go func() {
		e := fn(ctx)
		cancel()
		a.refreshInstalled()
		a.mu.Lock()
		a.cancel = nil
		a.view.Busy = false
		a.view.CanCancel = false
		a.view.Stage = ""
		a.view.CanVerify = a.view.GameVersion != ""
		if e != nil {
			a.view.Status = "Операция не выполнена"
			if errors.Is(e, context.Canceled) {
				a.view.Status = "Операция отменена"
			}
			a.view.Detail = e.Error()
		}
		a.mu.Unlock()
	}()
	return nil
}
func (a *App) set(status, detail string) {
	a.mu.Lock()
	defer a.mu.Unlock()
	a.view.Status = status
	a.view.Detail = detail
}
func (a *App) check() error {
	return a.run("check", "Проверяем обновления", func(ctx context.Context) error {
		checkCtx, cancel := context.WithTimeout(ctx, 18*time.Second)
		defer cancel()
		r, e := a.source.latest(checkCtx)
		a.refreshInstalled()
		a.mu.Lock()
		defer a.mu.Unlock()
		a.view.Checked = time.Now().Format(time.RFC3339)
		a.view.Connected = e == nil || errors.Is(e, ErrNoRelease)
		a.view.CanInstall = false
		a.view.CanSelfUpdate = false
		a.view.Signed = false
		a.view.GameLatest = ""
		a.view.LauncherLatest = ""
		a.release = Release{}
		if errors.Is(e, ErrNoRelease) {
			a.view.Status = "Релиз ещё не опубликован"
			a.view.Detail = "GitHub доступен. Доступной сборки игры пока нет."
			if a.view.CanPlay {
				a.view.Detail = "Установленная версия доступна без сети."
			}
			return nil
		}
		if e != nil {
			if ctx.Err() != nil {
				return ctx.Err()
			}
			a.view.Status = "Нет связи с обновлениями"
			a.view.Detail = "Можно играть в ранее установленную версию офлайн. " + e.Error()
			return nil
		}
		a.release = r
		a.view.Signed = r.Signed
		v := a.view.GameVersion
		var gOK bool
		if c := r.Manifest.Game; c != nil {
			p, ok := c.Platforms[platform()]
			gOK = ok
			if ok {
				a.view.GameLatest = c.Version
				old, err := a.game.current()
				a.view.CanInstall = v == "" || compareVersion(c.Version, v) > 0 || (compareVersion(c.Version, v) == 0 && (!a.view.CanPlay || err != nil || old.PackageHash != p.SHA256))
			}
		}
		if c := r.Manifest.Launcher; c != nil {
			if _, ok := c.Platforms[platform()]; ok {
				a.view.LauncherLatest = c.Version
				a.view.CanSelfUpdate = compareVersion(c.Version, launcherVersion) > 0
			}
		}
		switch {
		case a.view.CanInstall:
			a.view.Status = "Доступна новая сборка"
			a.view.Detail = "Пакет будет проверен перед установкой."
		case a.view.CanPlay:
			a.view.Status = "Готово к игре"
			a.view.Detail = "Установленная версия проверена."
		case !gOK:
			a.view.Status = "Нет сборки для этой платформы"
			a.view.Detail = "Проверка GitHub завершена; подождите подходящий релиз."
		default:
			a.view.Status = "Нужна проверка файлов"
			a.view.Detail = "Локальные данные повреждены или версия новее опубликованной."
		}
		return nil
	})
}
func (a *App) stop() {
	a.mu.Lock()
	defer a.mu.Unlock()
	if a.cancel != nil {
		a.cancel()
	}
}
func (a *App) gameUpdate() error {
	a.mu.Lock()
	c := a.release.Manifest.Game
	if c == nil || !a.view.CanInstall {
		a.mu.Unlock()
		return errors.New("игровой пакет недоступен")
	}
	p, ok := c.Platforms[platform()]
	asset := a.release.Assets[p.Asset]
	v := c.Version
	a.mu.Unlock()
	if !ok {
		return errors.New("no package for platform")
	}
	return a.run("download", "Устанавливаем игру", func(ctx context.Context) error {
		_, e := a.game.install(ctx, a.source, asset, p, v, a.progress)
		if e != nil {
			return e
		}
		a.mu.Lock()
		a.view.CanInstall = false
		a.view.Status = "Готово к игре"
		a.view.Detail = "Игра установлена, SHA-256 всех файлов совпадает."
		a.mu.Unlock()
		return nil
	})
}
func (a *App) verify() error {
	return a.run("verify", "Проверяем файлы", func(ctx context.Context) error {
		p, e := a.game.current()
		if e != nil {
			return e
		}
		e = a.game.verify(p, func(n, d int64) { a.progress("verify", n, d) })
		if e != nil {
			a.mu.Lock()
			a.view.CanPlay = false
			c := a.release.Manifest.Game
			if c != nil && compareVersion(c.Version, p.Version) >= 0 {
				_, a.view.CanInstall = c.Platforms[platform()]
			}
			a.mu.Unlock()
			return e
		}
		a.set("Файлы в порядке", "Контрольные суммы всех установленных файлов совпадают.")
		return ctx.Err()
	})
}
func (a *App) play() error {
	return a.run("verify", "Запускаем игру", func(ctx context.Context) error {
		p, e := a.game.current()
		if e != nil {
			return errors.New("игра ещё не установлена")
		}
		if ctx.Err() != nil {
			return ctx.Err()
		}
		if e = a.game.launch(p); e != nil {
			return e
		}
		a.set("Игра запущена", "Соединение с GitHub при запуске не требуется.")
		return nil
	})
}
func (a *App) selfUpdate() error {
	a.mu.Lock()
	c := a.release.Manifest.Launcher
	if c == nil || !a.view.CanSelfUpdate {
		a.mu.Unlock()
		return errors.New("обновление лаунчера недоступно")
	}
	p, ok := c.Platforms[platform()]
	asset := a.release.Assets[p.Asset]
	a.mu.Unlock()
	if !ok {
		return errors.New("no launcher package")
	}
	return a.run("download", "Обновляем лаунчер", func(ctx context.Context) error {
		if e := scheduleSelf(ctx, a.source, asset, p, a.game.Root, c.Version, a.headless, func(n, d int64) { a.progress("download", n, d) }); e != nil {
			return e
		}
		a.set("Перезапуск лаунчера", "Проверенный пакет установлен после закрытия окна.")
		go func() { time.Sleep(600 * time.Millisecond); a.quit() }()
		return nil
	})
}
func dataDirectory(explicit string) (string, error) {
	if explicit != "" {
		return explicit, nil
	}
	if p := os.Getenv("LOCALAPPDATA"); p != "" && runtime.GOOS == "windows" {
		return filepath.Join(p, "SINGLE-MMORPG"), nil
	}
	p, e := os.UserConfigDir()
	if e != nil {
		return "", fmt.Errorf("не удалось определить папку приложения: %w", e)
	}
	return filepath.Join(p, "SINGLE-MMORPG"), nil
}
