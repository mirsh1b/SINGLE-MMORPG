package main

import (
	"context"
	"errors"
	"os"
	"sync"
	"time"
)

type ActivityEvent struct {
	At      string `json:"at"`
	Stage   string `json:"stage"`
	Message string `json:"message"`
	Detail  string `json:"detail,omitempty"`
	Level   string `json:"level"`
}
type View struct {
	LauncherVersion           string          `json:"launcherVersion"`
	GameVersion               string          `json:"gameVersion"`
	GameLatest                string          `json:"gameLatest"`
	LauncherLatest            string          `json:"launcherLatest"`
	GamePublishedAt           string          `json:"gamePublishedAt"`
	GameLatestPublishedAt     string          `json:"gameLatestPublishedAt"`
	LauncherPublishedAt       string          `json:"launcherPublishedAt"`
	LauncherLatestPublishedAt string          `json:"launcherLatestPublishedAt"`
	ReleaseTag                string          `json:"releaseTag"`
	Channel                   string          `json:"channel"`
	Platform                  string          `json:"platform"`
	Directory                 string          `json:"directory"`
	Status                    string          `json:"status"`
	Detail                    string          `json:"detail"`
	Stage                     string          `json:"stage"`
	Progress                  int             `json:"progress"`
	ProgressKnown             bool            `json:"progressKnown"`
	Busy                      bool            `json:"busy"`
	Closing                   bool            `json:"closing"`
	CanPlay                   bool            `json:"canPlay"`
	CanInstall                bool            `json:"canInstall"`
	CanSelfUpdate             bool            `json:"canSelfUpdate"`
	CanVerify                 bool            `json:"canVerify"`
	CanCancel                 bool            `json:"canCancel"`
	Signed                    bool            `json:"signed"`
	Connected                 bool            `json:"connected"`
	Checked                   string          `json:"checked"`
	Events                    []ActivityEvent `json:"events"`
}
type App struct {
	headless bool
	mu       sync.Mutex
	view     View
	game     Installation
	source   Source
	release  Release
	cancel   context.CancelFunc
	jobDone  chan struct{}
	quit     func()
	quitOnce sync.Once
	lease    *WindowLease
}

func newApp(i Installation, s Source, quit func()) *App {
	a := &App{game: i, source: s, quit: quit, view: View{LauncherVersion: launcherVersion, Channel: "stable", Platform: platform(), Directory: i.Root, Status: "Запуск лаунчера", Detail: "Локальная игра работает без Интернета."}}
	// Open the window before hashing a possibly large installation. Never
	// advertise CanPlay until the async verification has actually succeeded.
	if p, e := i.current(); e == nil {
		a.view.GameVersion = p.Version
		a.view.GamePublishedAt = p.ReleasedAt
		a.view.CanVerify = true
	}
	a.recordLocked("startup", "Лаунчер запущен", "Локальный интерфейс готовится.", "info")
	return a
}
func (a *App) state() View {
	a.mu.Lock()
	defer a.mu.Unlock()
	v := a.view
	v.Events = append([]ActivityEvent(nil), v.Events...)
	return v
}
func short(s string) string {
	r := []rune(s)
	if len(r) > 400 {
		return string(r[:400]) + "…"
	}
	return s
}
func (a *App) recordLocked(stage, message, detail, level string) {
	a.view.Events = append(a.view.Events, ActivityEvent{time.Now().UTC().Format(time.RFC3339), stage, short(message), short(detail), level})
	if len(a.view.Events) > 40 {
		a.view.Events = append([]ActivityEvent(nil), a.view.Events[len(a.view.Events)-40:]...)
	}
}
func (a *App) refreshInstalled(ctx context.Context) (Installed, error) {
	p, e := a.game.current()
	play := false
	if e == nil {
		play = a.game.verifyContext(ctx, p, func(n, d int64) { a.progress("verify", n, d) }) == nil
	}
	if ctx.Err() != nil {
		return p, ctx.Err()
	}
	a.mu.Lock()
	defer a.mu.Unlock()
	if e == nil {
		a.view.GameVersion = p.Version
		a.view.GamePublishedAt = p.ReleasedAt
	} else {
		a.view.GameVersion = ""
		a.view.GamePublishedAt = ""
	}
	a.view.CanPlay = play
	a.view.CanVerify = e == nil && !a.view.Busy && !a.view.Closing
	return p, e
}

var stageLabel = map[string]string{"check": "Запрос официального релиза", "download": "Скачивание пакета", "extract": "Распаковка и проверка", "verify": "Контроль игровых файлов", "startup": "Запуск", "shutdown": "Завершение"}

func (a *App) progress(stage string, n, d int64) {
	a.mu.Lock()
	defer a.mu.Unlock()
	if a.view.Stage != stage {
		a.recordLocked(stage, stageLabel[stage], "", "info")
	}
	a.view.Stage = stage
	a.view.ProgressKnown = d > 0
	if d > 0 {
		a.view.Progress = int(100 * n / d)
		if a.view.Progress > 100 {
			a.view.Progress = 100
		}
		if a.view.Progress < 0 {
			a.view.Progress = 0
		}
	} else {
		a.view.Progress = 0
	}
}
func (a *App) run(stage, status string, fn func(context.Context) error) error {
	a.mu.Lock()
	if a.view.Closing {
		a.mu.Unlock()
		return errors.New("лаунчер закрывается")
	}
	if a.view.Busy {
		a.mu.Unlock()
		return errors.New("уже выполняется операция")
	}
	ctx, cancel := context.WithCancel(context.Background())
	done := make(chan struct{})
	a.cancel = cancel
	a.jobDone = done
	a.view.Busy = true
	a.view.CanCancel = true
	a.view.CanVerify = false
	a.view.Stage = stage
	a.view.Status = status
	a.view.Progress = 0
	a.view.ProgressKnown = false
	a.recordLocked(stage, status, "", "info")
	a.mu.Unlock()
	go func() {
		e := fn(ctx)
		cancel()
		a.mu.Lock()
		if e != nil {
			a.view.Status = "Операция не выполнена"
			level := "error"
			if errors.Is(e, context.Canceled) {
				a.view.Status = "Операция отменена"
				level = "warn"
			}
			a.view.Detail = e.Error()
			a.recordLocked(stage, a.view.Status, a.view.Detail, level)
		} else {
			a.recordLocked(stage, a.view.Status, a.view.Detail, "ok")
		}
		a.cancel = nil
		a.jobDone = nil
		a.view.Busy = false
		a.view.CanCancel = false
		a.view.Stage = ""
		a.view.ProgressKnown = false
		a.view.CanVerify = a.view.GameVersion != "" && !a.view.Closing
		if a.view.Closing {
			a.view.Status = "Закрываем лаунчер"
			a.view.Detail = "Фоновые операции завершены."
		}
		close(done)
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
		// The actual local install is checked even when GitHub is unavailable.
		prior, localErr := a.refreshInstalled(ctx)
		if ctx.Err() != nil {
			return ctx.Err()
		}
		exe, _ := os.Executable()
		launcherDate := ""
		if exe != "" {
			launcherDate = readLauncherReceipt(ctx, a.game.Root, exe)
		}
		a.progress("check", 0, 0)
		checkCtx, cancel := context.WithTimeout(ctx, 18*time.Second)
		defer cancel()
		r, e := a.source.latest(checkCtx)
		if ctx.Err() != nil {
			return ctx.Err()
		}
		gameDate, latestLauncherDate := "", ""
		if e == nil {
			if c := r.Manifest.Game; c != nil {
				gameDate = r.PublishedAt
				if p, ok := c.Platforms[platform()]; ok {
					gameDate = r.dateFor(p)
					if localErr == nil && prior.Version == c.Version && prior.PackageHash == p.SHA256 && gameDate != "" && prior.ReleasedAt != gameDate {
						prior.ReleasedAt = gameDate
						// Same verified version/package, only publication metadata changes.
						if ctx.Err() == nil {
							_ = atomicJSON(a.game.pointer(), prior)
						}
					}
				}
			}
			if c := r.Manifest.Launcher; c != nil {
				latestLauncherDate = r.PublishedAt
				if p, ok := c.Platforms[platform()]; ok {
					latestLauncherDate = r.dateFor(p)
					if exe != "" {
						if date := rememberLauncherRelease(ctx, a.game.Root, exe, p, c.Version, latestLauncherDate); date != "" {
							launcherDate = date
						}
					}
				}
			}
		}
		if ctx.Err() != nil {
			return ctx.Err()
		}
		a.mu.Lock()
		defer a.mu.Unlock()
		if localErr == nil {
			a.view.GamePublishedAt = prior.ReleasedAt
		}
		a.view.LauncherPublishedAt = launcherDate
		a.view.Checked = time.Now().UTC().Format(time.RFC3339)
		a.view.Connected = e == nil || errors.Is(e, ErrNoRelease)
		a.view.CanInstall = false
		a.view.CanSelfUpdate = false
		a.view.Signed = false
		a.view.GameLatest = ""
		a.view.LauncherLatest = ""
		a.view.GameLatestPublishedAt = ""
		a.view.LauncherLatestPublishedAt = ""
		a.view.ReleaseTag = ""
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
			a.view.Status = "Нет связи с обновлениями"
			a.view.Detail = "Можно играть в ранее установленную версию офлайн. " + e.Error()
			return nil
		}
		a.release = r
		a.view.Signed = r.Signed
		a.view.ReleaseTag = r.Tag
		v := a.view.GameVersion
		var gOK bool
		if c := r.Manifest.Game; c != nil {
			p, ok := c.Platforms[platform()]
			gOK = ok
			a.view.GameLatest = c.Version
			a.view.GameLatestPublishedAt = gameDate
			if ok {
				a.view.CanInstall = v == "" || compareVersion(c.Version, v) > 0 || (compareVersion(c.Version, v) == 0 && (!a.view.CanPlay || localErr != nil || prior.PackageHash != p.SHA256))
			}
		}
		if c := r.Manifest.Launcher; c != nil {
			a.view.LauncherLatest = c.Version
			a.view.LauncherLatestPublishedAt = latestLauncherDate
			if _, ok := c.Platforms[platform()]; ok {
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
	cancel := a.cancel
	if cancel != nil && a.view.CanCancel {
		a.view.CanCancel = false
		a.recordLocked(a.view.Stage, "Запрошена отмена", "Останавливаем текущую операцию.", "warn")
	}
	a.mu.Unlock()
	if cancel != nil {
		cancel()
	}
}

// Block new work before cancellation. Wait for staging cleanup/atomic
// commits before releasing the process-owned lock or letting a helper swap.
func (a *App) beginClose() <-chan struct{} {
	a.mu.Lock()
	if !a.view.Closing {
		a.view.Closing = true
		a.view.CanCancel = false
		a.view.CanVerify = false
		a.view.Status = "Закрываем лаунчер"
		a.view.Detail = "Завершаем фоновые операции. Игра продолжит работать."
		a.recordLocked("shutdown", a.view.Status, a.view.Detail, "info")
	}
	cancel, done := a.cancel, a.jobDone
	a.mu.Unlock()
	if cancel != nil {
		cancel()
	}
	return done
}
func (a *App) shutdown() {
	done := a.beginClose()
	if a.source.client != nil {
		a.source.client.CloseIdleConnections()
	}
	if done != nil {
		<-done
	}
	if a.source.client != nil {
		a.source.client.CloseIdleConnections()
	}
}
func (a *App) requestQuit() { a.beginClose(); a.quitOnce.Do(a.quit) }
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
	date := a.release.dateFor(p)
	a.mu.Unlock()
	if !ok {
		return errors.New("no package for platform")
	}
	return a.run("download", "Устанавливаем игру", func(ctx context.Context) error {
		installed, e := a.game.install(ctx, a.source, asset, p, v, a.progress, date)
		if e != nil {
			return e
		}
		a.mu.Lock()
		defer a.mu.Unlock()
		a.view.GameVersion = installed.Version
		a.view.GamePublishedAt = installed.ReleasedAt
		a.view.CanPlay = true
		a.view.CanInstall = false
		a.view.Status = "Готово к игре"
		a.view.Detail = "Игра установлена, SHA-256 всех файлов совпадает."
		return nil
	})
}
func (a *App) verify() error {
	return a.run("verify", "Проверяем файлы", func(ctx context.Context) error {
		p, e := a.game.current()
		if e != nil {
			return e
		}
		e = a.game.verifyContext(ctx, p, func(n, d int64) { a.progress("verify", n, d) })
		if e != nil {
			if errors.Is(e, context.Canceled) {
				return e
			}
			a.mu.Lock()
			a.view.CanPlay = false
			c := a.release.Manifest.Game
			if c != nil && compareVersion(c.Version, p.Version) >= 0 {
				_, a.view.CanInstall = c.Platforms[platform()]
			}
			a.mu.Unlock()
			return e
		}
		a.mu.Lock()
		a.view.CanPlay = true
		a.mu.Unlock()
		a.set("Файлы в порядке", "Контрольные суммы всех установленных файлов совпадают.")
		return nil
	})
}
func (a *App) play() error {
	return a.run("verify", "Запускаем игру", func(ctx context.Context) error {
		p, e := a.game.current()
		if e != nil {
			return errors.New("игра ещё не установлена")
		}
		if e = a.game.launchContext(ctx, p, func(n, d int64) { a.progress("verify", n, d) }); e != nil {
			return e
		}
		a.mu.Lock()
		a.view.CanPlay = true
		a.mu.Unlock()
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
	version := c.Version
	a.mu.Unlock()
	if !ok {
		return errors.New("no launcher package")
	}
	return a.run("download", "Обновляем лаунчер", func(ctx context.Context) error {
		if e := scheduleSelf(ctx, a.source, asset, p, a.game.Root, version, a.headless, func(n, d int64) { a.progress("download", n, d) }); e != nil {
			return e
		}
		a.set("Перезапуск лаунчера", "Проверенный пакет будет установлен после закрытия окна.")
		a.mu.Lock()
		a.recordLocked("shutdown", a.view.Status, a.view.Detail, "ok")
		a.mu.Unlock()
		// The verified helper owns the scheduled update now, not a lingering UI
		// task. Shutdown joins this worker and then releases the launcher lock.
		a.requestQuit()
		return nil
	})
}
