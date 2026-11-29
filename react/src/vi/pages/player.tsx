import { useState } from 'react'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { runAction, runActionQuiet } from '@/lib/actions'
import { useI18n } from '@/lib/i18n'
import { Field, NumberField, ValueRow, formatVector } from '@/vi/components'
import type { ViSnapshot } from '@/vi/types'

type Props = {
  snapshot: ViSnapshot | null
  refresh: () => void
}

export function ViPlayerPage({ snapshot, refresh }: Props) {
  const { t, lang } = useI18n()
  const player = snapshot?.player
  const [health, setHealth] = useState('200')
  const [wanted, setWanted] = useState([0])
  const [freezeWanted, setFreezeWanted] = useState(false)
  const [withVehicle, setWithVehicle] = useState(true)
  const [x, setX] = useState('0')
  const [y, setY] = useState('0')
  const [z, setZ] = useState('0')
  const [cashAmount, setCashAmount] = useState('100000')
  const cash = snapshot?.cash

  const toggleGod = async (enabled: boolean) => {
    await runActionQuiet('vi.player.godMode', { enabled })
    refresh()
  }

  const readPosition = () => {
    if (!player?.position) return
    setX(player.position.x.toFixed(2))
    setY(player.position.y.toFixed(2))
    setZ(player.position.z.toFixed(2))
  }

  const formatCash = (amount: number) =>
    amount.toLocaleString(lang === 'zh' ? 'zh-CN' : 'en-US')

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.player.title')}</CardTitle>
          <CardDescription>{t('vi.player.hint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid gap-5 md:grid-cols-2">
          <div>
            <ValueRow label={t('vi.session.entity')} value={player?.ped || '—'} />
            <ValueRow label={t('vi.session.position')} value={formatVector(player?.position, 2)} />
            <ValueRow label={t('vi.session.maxHealth')} value={player?.maxHealth ?? 0} />
          </div>
          <div className="flex flex-col gap-3">
            <label className="flex items-center justify-between rounded-xl border border-border/60 px-4 py-3 text-sm">
              <span>{t('vi.player.godMode')}</span>
              <Switch checked={player?.god ?? false} onCheckedChange={toggleGod} />
            </label>
            <div className="rounded-xl border border-border/60 px-4 py-3">
              <div className="mb-2 flex items-center justify-between text-xs text-muted-foreground">
                <span>{t('vi.player.wanted')}</span>
                <span className="font-semibold text-foreground">{wanted[0]}</span>
              </div>
              <Slider
                value={wanted}
                min={0}
                max={6}
                step={1}
                onValueChange={(next) => setWanted(Array.isArray(next) ? next : [next])}
              />
              <div className="mt-3 flex flex-wrap gap-2">
                <Button
                  size="sm"
                  onClick={() => void runAction('vi.player.wanted', { level: wanted[0] })}
                >
                  {t('vi.player.setWanted')}
                </Button>
                <Button
                  size="sm"
                  variant="outline"
                  onClick={() => void runAction('vi.player.clearWanted', undefined, 'vi.player.clearWanted')}
                >
                  {t('vi.player.clearWanted')}
                </Button>
              </div>
              <label className="mt-3 flex items-center justify-between text-sm">
                <span>{t('vi.player.freezeWanted')}</span>
                <Switch
                  checked={freezeWanted}
                  onCheckedChange={(enabled) => {
                    setFreezeWanted(enabled)
                    void runActionQuiet('vi.player.freezeWanted', {
                      enabled,
                      level: wanted[0],
                    })
                  }}
                />
              </label>
            </div>
          </div>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.player.health')}</CardTitle>
          <CardDescription>{t('vi.player.healthHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-3">
          <NumberField
            label={t('vi.player.healthValue')}
            value={health}
            onChange={setHealth}
            hint={t('vi.player.healthRange')}
          />
          <div className="flex flex-wrap gap-2">
            <Button
              onClick={() => void runAction('vi.player.setHealth', { value: Number(health) })}
            >
              {t('vi.player.applyHealth')}
            </Button>
            <Button
              variant="outline"
              onClick={() => void runAction('vi.player.refillHealth', undefined, 'vi.player.refillHealth')}
            >
              {t('vi.player.refillHealth')}
            </Button>
            <Button
              variant="outline"
              onClick={() => void runAction('vi.player.stamina', undefined, 'vi.player.stamina')}
            >
              {t('vi.player.refillStamina')}
            </Button>
          </div>
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.player.teleport')}</CardTitle>
          <CardDescription>{t('vi.player.teleportHint')}</CardDescription>
        </CardHeader>
        <CardContent className="flex flex-col gap-3">
          <label className="flex items-center justify-between text-sm">
            <span>{t('vi.player.includeVehicle')}</span>
            <Switch checked={withVehicle} onCheckedChange={setWithVehicle} />
          </label>
          <Button
            onClick={() =>
              void runAction('vi.player.teleportWaypoint', { includeVehicle: withVehicle })
            }
          >
            {t('vi.player.teleportWaypoint')}
          </Button>
          <Button
            variant="outline"
            onClick={() => void runAction('vi.player.copyPosition', undefined, 'vi.player.copyPosition')}
          >
            {t('vi.player.copyPosition')}
          </Button>
          <div className="grid grid-cols-3 gap-2">
            <NumberField label="X" value={x} onChange={setX} step={0.1} />
            <NumberField label="Y" value={y} onChange={setY} step={0.1} />
            <NumberField label="Z" value={z} onChange={setZ} step={0.1} />
          </div>
          <div className="flex flex-wrap gap-2">
            <Button
              onClick={() =>
                void runAction('vi.player.teleportCoords', {
                  x: Number(x),
                  y: Number(y),
                  z: Number(z),
                  includeVehicle: withVehicle,
                })
              }
            >
              {t('vi.player.teleportCoords')}
            </Button>
            <Button variant="outline" onClick={readPosition}>
              {t('vi.player.readPosition')}
            </Button>
          </div>
          <Field label={t('vi.player.currentPosition')}>
            <div className="font-mono text-xs text-muted-foreground">
              {formatVector(player?.position, 2)}
            </div>
          </Field>
        </CardContent>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.player.cash')}</CardTitle>
          <CardDescription>{t('vi.player.cashHint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid gap-4 md:grid-cols-2">
          <div>
            <ValueRow
              label={t('vi.player.cashValue')}
              value={cash?.valid ? formatCash(cash.amount) : '—'}
            />
            <p className="mt-2 text-xs leading-relaxed text-muted-foreground">
              {cash?.valid
                ? t('vi.player.cashVerified')
                : cash?.available
                  ? t('vi.player.cashWaiting')
                  : t('vi.player.cashUnavailable')}
            </p>
          </div>
          <div className="flex flex-col gap-3">
            <NumberField
              label={t('vi.player.cashAmount')}
              value={cashAmount}
              onChange={setCashAmount}
              hint={t('vi.player.cashRange')}
            />
            <div className="flex flex-wrap gap-2">
              <Button
                onClick={() => {
                  void runAction('vi.player.setCash', {
                    amount: Number(cashAmount),
                  }).then((ok) => {
                    if (ok) refresh()
                  })
                }}
              >
                {t('vi.player.setCash')}
              </Button>
              <Button
                variant="outline"
                onClick={() => {
                  void runAction('vi.player.addCash', {
                    delta: Number(cashAmount),
                  }).then((ok) => {
                    if (ok) refresh()
                  })
                }}
              >
                {t('vi.player.addCash')}
              </Button>
            </div>
          </div>
        </CardContent>
      </Card>
    </div>
  )
}
