import { useEffect, useState } from 'react'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { runAction, runActionQuiet } from '@/lib/actions'
import { call } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import { formatClock } from '@/vi/components'
import type { ViSnapshot, ViWeather } from '@/vi/types'

type Props = {
  snapshot: ViSnapshot | null
}

export function ViWorldPage({ snapshot }: Props) {
  const { t, lang } = useI18n()
  const world = snapshot?.world
  const [hour, setHour] = useState([12])
  const [minute, setMinute] = useState([0])
  const [second, setSecond] = useState([0])
  const [paused, setPaused] = useState(false)
  const [scale, setScale] = useState('0.5')
  const [weather, setWeather] = useState<ViWeather | null>(null)
  const [weatherHash, setWeatherHash] = useState('0')

  useEffect(() => {
    let alive = true
    call<ViWeather>('vi.world.weather')
      .then((result) => {
        if (!alive) return
        setWeather(result)
        if (result?.current) setWeatherHash(String(result.current))
      })
      .catch(() => {})
    return () => {
      alive = false
    }
  }, [])

  const weatherLabel = (hash: number) => {
    const found = weather?.types.find((item) => item.hash === hash)
    if (!found) return `0x${hash.toString(16).toUpperCase()}`
    return lang === 'en' ? found.nameEn : found.name
  }

  const readClock = () => {
    if (!world) return
    setHour([world.hour])
    setMinute([world.minute])
    setSecond([world.second])
    setPaused(world.clockPaused)
  }

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.world.title')}</CardTitle>
          <CardDescription>{t('vi.world.hint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-wrap items-center gap-4">
          <div className="rounded-2xl border border-border/60 px-6 py-4">
            <div className="text-xs text-muted-foreground">{t('vi.world.clock')}</div>
            <div className="mt-1 font-mono text-3xl font-semibold tracking-tight">
              {world ? formatClock(world.hour, world.minute, world.second) : '--:--:--'}
            </div>
          </div>
          <Button variant="outline" onClick={readClock}>
            {t('vi.world.readClock')}
          </Button>
          <Button
            onClick={() => void runAction('vi.world.addHour', undefined, 'vi.world.addHour')}
          >
            {t('vi.world.addHour')}
          </Button>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.world.setTime')}</CardTitle>
          <CardDescription>{t('vi.world.setTimeHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-4">
          <div>
            <div className="mb-2 flex justify-between text-xs text-muted-foreground">
              <span>{t('vi.world.hour')}</span>
              <span>{hour[0]}</span>
            </div>
            <Slider
              value={hour}
              min={0}
              max={23}
              step={1}
              onValueChange={(next) => setHour(Array.isArray(next) ? next : [next])}
            />
          </div>
          <div>
            <div className="mb-2 flex justify-between text-xs text-muted-foreground">
              <span>{t('vi.world.minute')}</span>
              <span>{minute[0]}</span>
            </div>
            <Slider
              value={minute}
              min={0}
              max={59}
              step={1}
              onValueChange={(next) => setMinute(Array.isArray(next) ? next : [next])}
            />
          </div>
          <div>
            <div className="mb-2 flex justify-between text-xs text-muted-foreground">
              <span>{t('vi.world.second')}</span>
              <span>{second[0]}</span>
            </div>
            <Slider
              value={second}
              min={0}
              max={59}
              step={1}
              onValueChange={(next) => setSecond(Array.isArray(next) ? next : [next])}
            />
          </div>
          <Button
            onClick={() =>
              void runAction('vi.world.setTime', {
                hour: hour[0],
                minute: minute[0],
                second: second[0],
              })
            }
          >
            {t('vi.world.applyTime')}
          </Button>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.world.pauseClock')}</CardTitle>
          <CardDescription>{t('vi.world.pauseHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-4">
          <label className="flex items-center justify-between rounded-xl border border-border/60 px-4 py-3 text-sm">
            <span>{t('vi.world.pauseClock')}</span>
            <Switch
              checked={world?.clockPaused ?? paused}
              onCheckedChange={(enabled) => {
                setPaused(enabled)
                void runActionQuiet('vi.world.pauseClock', { paused: enabled })
              }}
            />
          </label>
          <div className="rounded-xl border border-border/60 p-3 text-xs leading-relaxed text-muted-foreground">
            {t('vi.world.note')}
          </div>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.world.timeScale')}</CardTitle>
          <CardDescription>{t('vi.world.timeScaleHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-3">
          <div className="flex items-center justify-between text-xs text-muted-foreground">
            <span>{t('vi.world.timeScaleValue')}</span>
            <span className="font-semibold text-foreground">
              {(world?.timeScale ?? 1).toFixed(2)}
            </span>
          </div>
          <input
            type="range"
            min={0.1}
            max={1}
            step={0.05}
            value={Number(scale)}
            onChange={(event) => setScale(event.currentTarget.value)}
            className="w-full accent-primary"
          />
          <div className="flex flex-wrap gap-2">
            <Button
              onClick={() =>
                void runAction('vi.world.timeScale', { scale: Number(scale) })
              }
            >
              {t('vi.world.applyTimeScale')}
            </Button>
            <Button
              variant="outline"
              onClick={() =>
                void runAction('vi.world.timeScale', { restore: true })
              }
            >
              {t('vi.world.restoreTimeScale')}
            </Button>
          </div>
          <div className="rounded-xl border border-border/60 p-3 text-xs leading-relaxed text-muted-foreground">
            {t('vi.world.timeScaleNote')}
          </div>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.world.weather')}</CardTitle>
          <CardDescription>{t('vi.world.weatherHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-3">
          <div className="flex items-center justify-between text-xs text-muted-foreground">
            <span>{t('vi.world.currentWeather')}</span>
            <span className="font-semibold text-foreground">
              {world?.weatherValid ? weatherLabel(world.weather) : t('vi.common.unavailable')}
            </span>
          </div>
          <select
            value={weatherHash}
            onChange={(event) => setWeatherHash(event.currentTarget.value)}
            className="h-8 w-full rounded-lg border border-input bg-transparent px-2.5 text-sm outline-none focus-visible:border-ring focus-visible:ring-3 focus-visible:ring-ring/50 dark:bg-input/30"
          >
            {(weather?.types ?? []).map((item) => (
              <option key={item.hash} value={String(item.hash)}>
                {lang === 'en' ? item.nameEn : item.name}
              </option>
            ))}
          </select>
          <div className="flex flex-wrap gap-2">
            <Button
              disabled={!weather?.available || weather.types.length === 0}
              onClick={() =>
                void runAction('vi.world.weather', { hash: Number(weatherHash) })
              }
            >
              {t('vi.world.applyWeather')}
            </Button>
            <Button
              variant="outline"
              onClick={() => void runAction('vi.world.weather', { restore: true })}
            >
              {t('vi.world.restoreWeather')}
            </Button>
          </div>
        </CardContent>
      </Card>
    </div>
  )
}
