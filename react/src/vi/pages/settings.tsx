import { useEffect, useState } from 'react'
import { Badge } from '@/components/ui/badge'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Switch } from '@/components/ui/switch'
import { runAction } from '@/lib/actions'
import { call } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import { Field, ValueRow } from '@/vi/components'
import type { ViSettings, ViUpdateState } from '@/vi/types'

type LogEntry = {
  level: string
  line: string
  time?: string
}

const Hotkeys = ['M', 'Insert', 'Home', 'Delete', 'F1', 'F2', 'F3', 'F4', 'F5', 'F6', 'F7', 'F8', 'F9', 'F10', 'F11', 'F12']
const UpdateStatusKeys: Record<string, string> = {
  equal: 'vi.update.statusEqual',
  localNewer: 'vi.update.statusLocalNewer',
  remoteNewer: 'vi.update.statusRemoteNewer',
  unknown: 'vi.update.statusUnknown',
}

export function ViSettingsPage() {
  const { t, lang } = useI18n()
  const [state, setState] = useState<ViSettings | null>(null)
  const [hotkey, setHotkey] = useState('M')
  const [stackTrace, setStackTrace] = useState(true)
  const [allowUnknown, setAllowUnknown] = useState(false)
  const [update, setUpdate] = useState<ViUpdateState | null>(null)
  const [entries, setEntries] = useState<LogEntry[]>([])
  const [total, setTotal] = useState(0)

  const loadState = () => {
    call<ViSettings>('settings.state')
      .then((value) => {
        setState(value)
        setHotkey(value.hotkey || 'M')
        setStackTrace(Boolean(value.stackTrace))
        setAllowUnknown(Boolean(value.allowUnknownProfile))
      })
      .catch(() => setState(null))
  }

  const loadLog = () => {
    call<{ total: number; items: LogEntry[] }>('log.recent', { count: 80 })
      .then((value) => {
        setEntries(Array.isArray(value.items) ? value.items : [])
        setTotal(value.total ?? 0)
      })
      .catch(() => setEntries([]))
  }

  const loadUpdate = () => {
    call<ViUpdateState>('update.status')
      .then(setUpdate)
      .catch(() => setUpdate(null))
  }

  useEffect(() => {
    loadState()
    loadUpdate()
    loadLog()
  }, [])

  useEffect(() => {
    if (!update?.checking) return
    const timer = window.setInterval(loadUpdate, 1500)
    return () => window.clearInterval(timer)
  }, [update?.checking])

  const save = async () => {
    const ok = await runAction('settings.save', {
      lang,
      hotkey,
      stackTrace,
      allowUnknownProfile: allowUnknown,
    })
    if (ok) loadState()
  }

  const changeLanguage = (code: string) => {
    if (code === lang) return
    void runAction('settings.setLanguage', { code }, 'settings.language')
  }

  const checkUpdate = async () => {
    const ok = await runAction('update.check', undefined, 'vi.update.check')
    if (ok) {
      loadUpdate()
    }
  }

  const openUpdate = () => {
    void runAction('update.open', {
      url: update?.releaseUrl || 'https://github.com/YuiNijika/XMenu/releases',
    }, 'vi.update.open')
  }

  const skipUpdate = async () => {
    const ok = await runAction('update.skip', undefined, 'vi.update.skip')
    if (ok) loadUpdate()
  }

  const laterUpdate = async (hours: number, labelKey: string) => {
    const ok = await runAction('update.later', { hours }, labelKey)
    if (ok) loadUpdate()
  }

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card>
        <CardHeader>
          <CardTitle>{t('vi.settings.basic')}</CardTitle>
          <CardDescription>{t('vi.settings.basicHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-4">
          <Field label={t('settings.language')}>
            <select
              value={lang}
              onChange={(event) => changeLanguage(event.currentTarget.value)}
              className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
            >
              <option value="zh">简体中文</option>
              <option value="en">English</option>
            </select>
          </Field>
          <Field label={t('settings.menuHotkey')}>
            <select
              value={hotkey}
              onChange={(event) => setHotkey(event.currentTarget.value)}
              className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
            >
              {Hotkeys.map((key) => (
                <option key={key} value={key}>{key}</option>
              ))}
            </select>
          </Field>
          <label className="flex items-center justify-between rounded-xl border border-border/60 px-4 py-3 text-sm">
            <span>{t('vi.settings.stackTrace')}</span>
            <Switch checked={stackTrace} onCheckedChange={setStackTrace} />
          </label>
          <label className="flex items-center justify-between rounded-xl border border-border/60 px-4 py-3 text-sm">
            <span>{t('vi.settings.allowUnknown')}</span>
            <Switch checked={allowUnknown} onCheckedChange={setAllowUnknown} />
          </label>
          <Button onClick={() => void save()}>{t('vi.common.save')}</Button>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.settings.paths')}</CardTitle>
          <CardDescription>{t('vi.settings.pathsHint')}</CardDescription>
        </CardHeader>
        <CardContent>
          <ValueRow label={t('vi.settings.configPath')} value={state?.configPath || '—'} />
          <ValueRow label={t('vi.settings.logPath')} value={state?.logPath || '—'} />
          <ValueRow label={t('vi.settings.windowSize')} value={`${state?.width ?? '—'} × ${state?.height ?? '—'}`} />
        </CardContent>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.update.title')}</CardTitle>
          <CardDescription>{t('vi.update.hint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-4">
          <ValueRow
            label={t('vi.update.local')}
            value={<Badge variant="secondary">{update?.currentVersion || '—'}</Badge>}
          />
          <ValueRow
            label={t('vi.update.remote')}
            value={<Badge variant={update?.available ? 'default' : 'secondary'}>{update?.latestVersion || t('vi.update.statusUnknown')}</Badge>}
          />
          <ValueRow
            label={t('vi.update.status')}
            value={update?.checking ? t('vi.update.checking') : t(UpdateStatusKeys[update?.status ?? 'unknown'])}
          />
          <ValueRow
            label={t('vi.update.source')}
            value={update?.source || '—'}
          />
          <div className="flex flex-wrap gap-2">
            <Button variant="outline" disabled={update?.checking} onClick={() => void checkUpdate()}>
              {update?.checking ? t('vi.update.checking') : t('vi.update.check')}
            </Button>
            <Button variant="outline" onClick={openUpdate}>
              {t('vi.update.open')}
            </Button>
            <Button variant="outline" disabled={!update?.available} onClick={() => void skipUpdate()}>
              {t('vi.update.skip')}
            </Button>
          </div>
          <div className="flex flex-wrap items-center gap-2">
            <span className="text-xs text-muted-foreground">{t('vi.update.later')}</span>
            <Button variant="outline" size="sm" onClick={() => void laterUpdate(24, 'vi.update.later1d')}>
              {t('vi.update.later1d')}
            </Button>
            <Button variant="outline" size="sm" onClick={() => void laterUpdate(72, 'vi.update.later3d')}>
              {t('vi.update.later3d')}
            </Button>
            <Button variant="outline" size="sm" onClick={() => void laterUpdate(168, 'vi.update.later7d')}>
              {t('vi.update.later7d')}
            </Button>
          </div>
        </CardContent>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.settings.log')}</CardTitle>
          <CardDescription>{t('vi.settings.logHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-3">
          <div className="flex flex-wrap items-center gap-2">
            <Button variant="outline" onClick={loadLog}>{t('vi.common.refresh')}</Button>
            <Button variant="outline" onClick={() => void runAction('log.copy', undefined, 'vi.settings.copyLog')}>
              {t('vi.settings.copyLog')}
            </Button>
            <span className="text-xs text-muted-foreground">
              {t('vi.settings.logTotal')} {total}
            </span>
          </div>
          <div className="max-h-80 overflow-auto rounded-xl border border-border/60 bg-muted/20 p-3 font-mono text-[11px] leading-relaxed">
            {entries.length === 0 ? (
              <div className="text-muted-foreground">{t('vi.settings.emptyLog')}</div>
            ) : (
              entries.map((entry, index) => (
                <div
                  key={`${entry.time ?? ''}-${index}`}
                  className={
                    entry.level === 'error'
                      ? 'text-destructive'
                      : entry.level === 'warn'
                        ? 'text-warning'
                        : 'text-muted-foreground'
                  }
                >
                  {entry.line}
                </div>
              ))
            )}
          </div>
        </CardContent>
      </Card>
    </div>
  )
}
