import { useState } from 'react'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { runAction, runActionQuiet } from '@/lib/actions'
import { useI18n } from '@/lib/i18n'
import { formatClock } from '@/vi/components'
import type { ViSnapshot } from '@/vi/types'

type Props = {
  snapshot: ViSnapshot | null
}

export function ViWorldPage({ snapshot }: Props) {
  const { t } = useI18n()
  const world = snapshot?.world
  const [hour, setHour] = useState([12])
  const [minute, setMinute] = useState([0])
  const [second, setSecond] = useState([0])
  const [paused, setPaused] = useState(false)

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
    </div>
  )
}
