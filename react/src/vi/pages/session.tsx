import { Button } from '@/components/ui/button'
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from '@/components/ui/card'
import { runAction } from '@/lib/actions'
import { useI18n } from '@/lib/i18n'
import { StatusBadge, ValueRow, formatVector } from '@/vi/components'
import type { ViSnapshot } from '@/vi/types'

type Props = {
  snapshot: ViSnapshot | null
  error: string | null
  refresh: () => void
}

const StateKeys: Record<string, string> = {
  uninitialized: 'vi.runtime.state.uninitialized',
  probing: 'vi.runtime.state.probing',
  ready: 'vi.runtime.state.ready',
  profileMismatch: 'vi.runtime.state.profileMismatch',
  patternMismatch: 'vi.runtime.state.patternMismatch',
  hookFailed: 'vi.runtime.state.hookFailed',
  shutdown: 'vi.runtime.state.shutdown',
}

export function ViSessionPage({ snapshot, error, refresh }: Props) {
  const { t } = useI18n()
  const runtime = snapshot?.runtime
  const player = snapshot?.player
  const vehicle = snapshot?.vehicle
  const world = snapshot?.world

  const reinitialize = async () => {
    const ok = await runAction('vi.runtime.reinitialize', undefined, 'vi.session.reinitialize')
    if (ok) {
      window.setTimeout(refresh, 900)
    }
  }

  return (
    <div className="grid gap-5 lg:grid-cols-2">
      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle className="flex flex-wrap items-center gap-2">
            {t('vi.session.runtime')}
            <StatusBadge ok={Boolean(runtime?.ready)}>
              {t(StateKeys[runtime?.state ?? ''] ?? 'vi.runtime.state.unknown')}
            </StatusBadge>
          </CardTitle>
          <CardDescription>{t('vi.session.runtimeHint')}</CardDescription>
        </CardHeader>
        <CardContent className="grid gap-x-8 gap-y-0 md:grid-cols-2">
          <ValueRow label={t('vi.session.profile')} value={runtime?.profile ?? '—'} />
          <ValueRow label={t('vi.session.handlers')} value={runtime?.handlerCount ?? '—'} />
          <ValueRow label={t('vi.session.imageBase')} value={runtime?.imageBase || '—'} />
          <ValueRow label={t('vi.session.imageSize')} value={runtime?.imageSize ?? '—'} />
          <div className="md:col-span-2">
            <ValueRow label={t('vi.session.status')} value={runtime?.status || '—'} />
          </div>
        </CardContent>
        <div className="flex flex-wrap gap-2 px-4">
          <Button onClick={() => void reinitialize()}>{t('vi.session.reinitialize')}</Button>
          <Button variant="outline" onClick={refresh}>
            {t('vi.common.refresh')}
          </Button>
        </div>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.session.player')}</CardTitle>
          <CardDescription>{t('vi.session.playerHint')}</CardDescription>
        </CardHeader>
        <CardContent>
          <ValueRow label={t('vi.session.entity')} value={player?.ped || '—'} />
          <ValueRow label={t('vi.session.position')} value={formatVector(player?.position)} />
          <ValueRow label={t('vi.session.maxHealth')} value={player?.maxHealth ?? 0} />
          <ValueRow
            label={t('vi.session.god')}
            value={t(player?.god ? 'vi.common.enabled' : 'vi.common.disabled')}
          />
        </CardContent>
      </Card>

      <Card>
        <CardHeader>
          <CardTitle>{t('vi.session.vehicle')}</CardTitle>
          <CardDescription>{t('vi.session.vehicleHint')}</CardDescription>
        </CardHeader>
        <CardContent>
          <ValueRow
            label={t('vi.session.vehicle')}
            value={vehicle?.valid ? vehicle.vehicle : t('vi.common.unavailable')}
          />
          <ValueRow label={t('vi.session.position')} value={formatVector(vehicle?.position)} />
          <ValueRow label={t('vi.session.rotation')} value={formatVector(vehicle?.rotation)} />
          <ValueRow
            label={t('vi.session.upsideDown')}
            value={t(vehicle?.upsideDown ? 'vi.common.yes' : 'vi.common.no')}
          />
        </CardContent>
      </Card>

      <Card className="lg:col-span-2">
        <CardHeader>
          <CardTitle>{t('vi.session.world')}</CardTitle>
        </CardHeader>
        <CardContent className="grid gap-x-8 md:grid-cols-3">
          <ValueRow
            label={t('vi.world.clock')}
            value={
              world
                ? `${String(world.hour).padStart(2, '0')}:${String(world.minute).padStart(2, '0')}:${String(world.second).padStart(2, '0')}`
                : '—'
            }
          />
          <ValueRow
            label={t('vi.world.pauseClock')}
            value={t(world?.clockPaused ? 'vi.common.enabled' : 'vi.common.disabled')}
          />
          <ValueRow
            label={t('vi.session.worldReady')}
            value={t(world?.valid ? 'vi.common.yes' : 'vi.common.no')}
          />
        </CardContent>
        {error ? <div className="px-4 pb-2 text-xs text-destructive">{error}</div> : null}
      </Card>
    </div>
  )
}
