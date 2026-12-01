import { useEffect, useState } from 'react'
import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { Slider } from '@/components/ui/slider'
import { Switch } from '@/components/ui/switch'
import { toast } from '@/components/ui/toast'
import { runAction, runActionQuiet } from '@/lib/actions'
import { call } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import { Field, NumberField, ValueRow, formatVector } from '@/vi/components'
import type { ViSnapshot } from '@/vi/types'

const ArmourPartCount = 6

function ProtectionRow({
  label,
  hint,
  checked,
  disabled,
  onChange,
}: {
  label: string
  hint?: string
  checked: boolean
  disabled?: boolean
  onChange: (enabled: boolean) => void
}) {
  return (
    <div className="rounded-xl border border-border/60 px-4 py-3">
      <label className="flex min-h-6 items-center justify-between gap-4 text-sm">
        <span>{label}</span>
        <Switch checked={checked} disabled={disabled} onCheckedChange={onChange} />
      </label>
      {hint ? (
        <p className="mt-1.5 text-[11px] leading-relaxed text-muted-foreground">
          {hint}
        </p>
      ) : null}
    </div>
  )
}

type Props = {
  snapshot: ViSnapshot | null
  refresh: () => void
}

export function ViPlayerPage({ snapshot, refresh }: Props) {
  const { t, lang } = useI18n()
  const player = snapshot?.player
  const [health, setHealth] = useState('200')
  const [depletion, setDepletion] = useState('1')
  const [recharge, setRecharge] = useState('1')
  const [wanted, setWanted] = useState([0])
  const [freezeWanted, setFreezeWanted] = useState(false)
  const [withVehicle, setWithVehicle] = useState(true)
  const [x, setX] = useState('0')
  const [y, setY] = useState('0')
  const [z, setZ] = useState('0')
  const [cashAmount, setCashAmount] = useState('100000')
  const [maxWanted, setMaxWanted] = useState('6')
  const [noclipSpeed, setNoclipSpeed] = useState('10')
  const cash = snapshot?.cash
  const protections = snapshot?.protections
  const teleport = snapshot?.teleport
  const progress = snapshot?.progress

  useEffect(() => {
    if (player) setMaxWanted(String(player.maxWanted))
  }, [player?.maxWanted])

  useEffect(() => {
    if (protections) setNoclipSpeed(String(protections.noclipSpeed))
  }, [protections?.noclipSpeed])

  const toggleGod = async (enabled: boolean) => {
    await runActionQuiet('vi.player.godMode', { enabled })
    refresh()
  }

  const toggleProtection = async (feature: string, enabled: boolean) => {
    await runActionQuiet('vi.player.protections', { feature, enabled })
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

  type CashReply = { queued?: boolean; amount?: number; valid?: boolean }

  const cashAction = async (
    method: 'vi.player.setCash' | 'vi.player.addCash' | 'vi.player.addCashTransaction',
    params: Record<string, unknown>,
  ) => {
    const label = t(method)
    try {
      const result = await call<CashReply>(method, params)
      refresh()
      const description = result?.queued
        ? `${label} · ${t('vi.player.cashQueued')}`
        : result?.valid
          ? `${label} · ${t('vi.player.cashNow')} ${formatCash(result.amount ?? 0)}`
          : label
      toast.add({ type: 'success', title: t('react.done'), description })
    } catch (reason: unknown) {
      const message = reason instanceof Error ? reason.message : String(reason)
      toast.add({
        type: 'error',
        title: t('react.failed'),
        description: message ? `${label} · ${message}` : label,
      })
    }
  }

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.player.title')}</CardTitle>
          <CardDescription>{t('vi.player.hint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid items-start gap-4 md:grid-cols-2">
          <div>
            <ValueRow label={t('vi.session.entity')} value={player?.ped || '—'} />
            <ValueRow label={t('vi.session.position')} value={formatVector(player?.position, 2)} />
            <ValueRow
              label={t('vi.player.currentHealth')}
              value={player?.valid ? player.health : '—'}
            />
            <ValueRow label={t('vi.session.maxHealth')} value={player?.maxHealth ?? 0} />
            <ValueRow
              label={t('vi.player.currentStamina')}
              value={player?.valid ? player.stamina.toFixed(1) : '—'}
            />
            <ValueRow
              label={t('vi.player.maxStamina')}
              value={player?.valid ? player.maxStamina.toFixed(1) : '—'}
            />
            <ValueRow
              label={t('vi.player.armourParts')}
              value={player ? `${player.armourParts ?? 0} / ${ArmourPartCount}` : '—'}
            />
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
          <div className="grid gap-3 sm:grid-cols-2">
            <NumberField
              label={t('vi.player.staminaDepletion')}
              value={depletion}
              onChange={setDepletion}
              step={0.1}
              hint={t('vi.player.staminaMultiplierHint')}
            />
            <NumberField
              label={t('vi.player.staminaRecharge')}
              value={recharge}
              onChange={setRecharge}
              step={0.1}
              hint={t('vi.player.staminaMultiplierHint')}
            />
          </div>
          <div className="flex flex-wrap gap-2">
            <Button
              variant="outline"
              onClick={() =>
                void runAction('vi.player.staminaModifiers', {
                  depletion: Number(depletion),
                  recharge: Number(recharge),
                })
              }
            >
              {t('vi.player.applyStaminaModifiers')}
            </Button>
            <Button
              variant="outline"
              onClick={() =>
                void runAction('vi.player.staminaModifiers', { reset: true })
              }
            >
              {t('vi.player.resetStaminaModifiers')}
            </Button>
          </div>
        </CardContent>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.player.protections')}</CardTitle>
          <CardDescription>{t('vi.player.protectionsHint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid items-start gap-3 lg:grid-cols-2">
          <div className="flex flex-col gap-2.5">
            <ProtectionRow
              label={t('vi.player.noRagdoll')}
              disabled={!protections?.noRagdollAvailable}
              checked={protections?.noRagdoll ?? false}
              onChange={(enabled) => void toggleProtection('noRagdoll', enabled)}
            />
            <ProtectionRow
              label={t('vi.player.invisible')}
              disabled={!protections?.invisibleAvailable}
              checked={protections?.invisible ?? false}
              onChange={(enabled) => void toggleProtection('invisible', enabled)}
            />
            <ProtectionRow
              label={t('vi.player.longBreath')}
              disabled={!protections?.longBreathAvailable}
              checked={protections?.longBreath ?? false}
              onChange={(enabled) => void toggleProtection('longBreath', enabled)}
            />
            <ProtectionRow
              label={t('vi.player.bulletproofTyres')}
              disabled={!protections?.bulletproofTyresAvailable}
              checked={protections?.bulletproofTyres ?? false}
              onChange={(enabled) => void toggleProtection('bulletproofTyres', enabled)}
            />
            <ProtectionRow
              label={t('vi.player.noclip')}
              hint={t('vi.player.noclipHint')}
              disabled={!protections?.noclipAvailable}
              checked={protections?.noclip ?? false}
              onChange={(enabled) => void toggleProtection('noclip', enabled)}
            />
          </div>
          <div className="flex flex-col gap-2.5">
            <div className="rounded-xl border border-border/60 p-4">
              <NumberField
                label={t('vi.player.noclipSpeed')}
                value={noclipSpeed}
                onChange={setNoclipSpeed}
                hint={t('vi.player.noclipSpeedHint')}
              />
              <div className="mt-3 flex justify-end">
                <Button
                  size="sm"
                  variant="outline"
                  onClick={() =>
                    void runAction('vi.player.protections', { speed: Number(noclipSpeed) })
                  }
                >
                  {t('vi.common.save')}
                </Button>
              </div>
            </div>
            <div className="rounded-xl border border-border/60 p-4">
              <NumberField
                label={t('vi.player.maxWanted')}
                value={maxWanted}
                onChange={setMaxWanted}
                hint={t('vi.player.maxWantedHint')}
              />
              <div className="mt-3 flex justify-end">
                <Button
                  size="sm"
                  variant="outline"
                  onClick={() =>
                    void runAction('vi.player.maxWanted', { level: Number(maxWanted) })
                  }
                >
                  {t('vi.player.applyMaxWanted')}
                </Button>
              </div>
            </div>
            <div className="rounded-xl border border-border/60 p-4">
              <p className="text-sm font-medium">{t('vi.player.refillArmour')}</p>
              <p className="mt-1 text-[11px] leading-relaxed text-muted-foreground">
                {player?.armourAvailable === false
                  ? t('vi.player.armourUnavailable')
                  : t('vi.player.refillArmourHint')}
              </p>
              <Button
                className="mt-3 w-full"
                variant="outline"
                disabled={player?.armourAvailable === false}
                onClick={() =>
                  void runAction('vi.player.refillArmour', undefined, 'vi.player.refillArmour')
                }
              >
                {t('vi.player.refillArmour')}
              </Button>
            </div>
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
          <ValueRow
            label={t('vi.player.teleportState')}
            value={t(`vi.teleport.state.${teleport?.state ?? 'idle'}`)}
          />
          {teleport?.busy ? (
            <Button
              variant="outline"
              onClick={() => void runAction('vi.player.cancelTeleport', undefined, 'vi.player.cancelTeleport')}
            >
              {t('vi.player.cancelTeleport')}
            </Button>
          ) : null}
        </CardContent>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.player.cash')}</CardTitle>
          <CardDescription>{t('vi.player.cashHint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid items-start gap-4 md:grid-cols-2">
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
                onClick={() =>
                  void cashAction('vi.player.setCash', { amount: Number(cashAmount) })
                }
              >
                {t('vi.player.setCash')}
              </Button>
              <Button
                variant="outline"
                onClick={() =>
                  void cashAction('vi.player.addCash', { delta: Number(cashAmount) })
                }
              >
                {t('vi.player.addCash')}
              </Button>
              <Button
                variant="outline"
                disabled={progress?.cashTransactionActive}
                onClick={() =>
                  void cashAction('vi.player.addCashTransaction', {
                    amount: Number(cashAmount),
                  })
                }
              >
                {t('vi.player.addCashTransaction')}
              </Button>
            </div>
            <p className="text-xs leading-relaxed text-muted-foreground">
              {t('vi.player.cashTransactionHint')}
            </p>
            <p className="text-xs leading-relaxed text-muted-foreground">
              {t(`vi.progress.state.${progress?.state ?? 'idle'}`)}
            </p>
          </div>
        </CardContent>
      </Card>
    </div>
  )
}
