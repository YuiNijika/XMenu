import { useEffect, useState } from 'react'
import { Alert, AlertDescription, AlertTitle } from '@/components/ui/alert'
import { Button } from '@/components/ui/button'
import { Shell, type MenuPage } from '@/components/menu/shell'
import { call, type CapabilityReport } from '@/lib/bridge'
import { useI18n } from '@/lib/i18n'
import type { MenuInfo } from '@/pages/settings'
import { ViAboutPage } from '@/vi/pages/about'
import { ViMapPage } from '@/vi/pages/map'
import { ViPlayerPage } from '@/vi/pages/player'
import { ViProgressPage } from '@/vi/pages/progress'
import { ViSessionPage } from '@/vi/pages/session'
import { ViSettingsPage } from '@/vi/pages/settings'
import { ViVehiclePage } from '@/vi/pages/vehicle'
import { ViWeaponPage } from '@/vi/pages/weapon'
import { ViWorldPage } from '@/vi/pages/world'
import { useViSnapshot } from '@/vi/use-snapshot'
import type { ViUpdateState } from '@/vi/types'

type ViPage = MenuPage & {
  titleKey: string
  subtitleKey: string
}

const ViPages: ViPage[] = [
  { id: 'session', label: 'vi.tab.session', titleKey: 'vi.tab.session', subtitleKey: 'vi.session.subtitle' },
  { id: 'player', label: 'vi.tab.player', titleKey: 'vi.tab.player', subtitleKey: 'vi.player.subtitle' },
  { id: 'weapon', label: 'vi.tab.weapon', titleKey: 'vi.tab.weapon', subtitleKey: 'vi.weapon.subtitle' },
  { id: 'vehicle', label: 'vi.tab.vehicle', titleKey: 'vi.tab.vehicle', subtitleKey: 'vi.vehicle.subtitle' },
  { id: 'map', label: 'vi.tab.map', titleKey: 'vi.tab.map', subtitleKey: 'vi.map.subtitle' },
  { id: 'progress', label: 'vi.tab.progress', titleKey: 'vi.tab.progress', subtitleKey: 'vi.progress.subtitle' },
  { id: 'world', label: 'vi.tab.world', titleKey: 'vi.tab.world', subtitleKey: 'vi.world.subtitle' },
  { id: 'about', label: 'vi.tab.about', titleKey: 'vi.tab.about', subtitleKey: 'vi.about.subtitle' },
  { id: 'settings', label: 'vi.tab.settings', titleKey: 'vi.tab.settings', subtitleKey: 'vi.settings.subtitle' },
]

type Props = {
  report: CapabilityReport | null
  info: MenuInfo | null
}

export function ViApp({ info }: Props) {
  const { t } = useI18n()
  const [activePage, setActivePage] = useState('session')
  const [update, setUpdate] = useState<ViUpdateState | null>(null)
  const { value: snapshot, error, refresh } = useViSnapshot()
  const current = ViPages.find((page) => page.id === activePage) ?? ViPages[0]

  useEffect(() => {
    void call('menu.setPage', { page: activePage }).catch(() => {})
  }, [activePage])

  useEffect(() => {
    let alive = true
    const loadUpdate = () => {
      call<ViUpdateState>('update.status')
        .then((value) => {
          if (alive) setUpdate(value)
        })
        .catch(() => {})
    }
    loadUpdate()
    const timer = window.setInterval(loadUpdate, 5000)
    return () => {
      alive = false
      window.clearInterval(timer)
    }
  }, [])

  const snoozeUpdate = async () => {
    await call('update.later', { hours: 24 }).catch(() => {})
    const next = await call<ViUpdateState>('update.status').catch(() => null)
    if (next) setUpdate(next)
  }

  const skipUpdate = async () => {
    await call('update.skip').catch(() => {})
    const next = await call<ViUpdateState>('update.status').catch(() => null)
    if (next) setUpdate(next)
  }

  const openUpdate = () => {
    void call('update.open', {
      url: update?.releaseUrl || 'https://github.com/YuiNijika/XMenu/releases',
    }).catch(() => {})
    void call('update.later', { hours: 24 }).catch(() => {})
    setUpdate((value) => value ? { ...value, prompt: false } : value)
  }

  return (
    <Shell
      pages={ViPages.map((page) => ({ id: page.id, label: t(page.label) }))}
      activePage={activePage}
      onSelect={setActivePage}
      title={t(current.titleKey)}
      subtitle={t(current.subtitleKey)}
      game="GTA VI"
      version={info?.version}
    >
      {update?.prompt ? (
        <Alert className="mb-5">
          <AlertTitle>{t('vi.update.promptTitle')}</AlertTitle>
          <AlertDescription className="flex flex-wrap items-center gap-2">
            <span>{t('vi.update.promptBody').replace('%s', update.latestVersion)}</span>
            <Button size="sm" variant="outline" onClick={openUpdate}>{t('vi.update.open')}</Button>
            <Button size="sm" variant="outline" onClick={() => void snoozeUpdate()}>{t('vi.update.later1d')}</Button>
            <Button size="sm" variant="outline" onClick={() => void skipUpdate()}>{t('vi.update.skip')}</Button>
          </AlertDescription>
        </Alert>
      ) : null}
      {error ? (
        <Alert className="mb-5">
          <AlertTitle>{t('react.capabilityFailed')}</AlertTitle>
          <AlertDescription>{error}</AlertDescription>
        </Alert>
      ) : null}
      {renderPage(activePage, snapshot, error, refresh, info)}
    </Shell>
  )
}

function renderPage(
  id: string,
  snapshot: ReturnType<typeof useViSnapshot>['value'],
  error: string | null,
  refresh: () => void,
  info: MenuInfo | null,
) {
  switch (id) {
    case 'player':
      return <ViPlayerPage snapshot={snapshot} refresh={refresh} />
    case 'weapon':
      return <ViWeaponPage refresh={refresh} />
    case 'vehicle':
      return <ViVehiclePage snapshot={snapshot} refresh={refresh} />
    case 'map':
      return <ViMapPage refresh={refresh} />
    case 'progress':
      return <ViProgressPage snapshot={snapshot} refresh={refresh} />
    case 'world':
      return <ViWorldPage snapshot={snapshot} />
    case 'about':
      return <ViAboutPage info={info} />
    case 'settings':
      return <ViSettingsPage />
    case 'session':
    default:
      return <ViSessionPage snapshot={snapshot} error={error} refresh={refresh} />
  }
}
