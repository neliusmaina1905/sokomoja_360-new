// pages/_app.js
import { useEffect, useRef, useState } from 'react'
import { useRouter } from 'next/router'
import axios from 'axios'
import NProgress from 'nprogress'
import Router from 'next/router'
import { ThemeProvider } from '@/context/ThemeContext'
import { AuthProvider } from '@/context/AuthContext'
import AdminLayout from '@/components/admin/AdminLayout'
import { ToastContainer } from 'react-toastify'
import 'bootstrap/dist/css/bootstrap.min.css'
import 'bootstrap-icons/font/bootstrap-icons.css'
import '@/styles/globals.css'
import '@/styles/nprogress.css'
import 'react-toastify/dist/ReactToastify.css'
import { App as CapacitorApp } from '@capacitor/app'
import { Capacitor } from '@capacitor/core'

// NProgress setup
NProgress.configure({ showSpinner: false, trickleSpeed: 120 })
Router.events.on('routeChangeStart', () => NProgress.start())
Router.events.on('routeChangeComplete', () => NProgress.done())
Router.events.on('routeChangeError', () => NProgress.done())

export default function App({ Component, pageProps }) {
  const router = useRouter()
  const historyRef = useRef([router.pathname])
  const [csrfToken, setCsrfToken] = useState('')

  // Track route history
  useEffect(() => {
    const onRoute = url => {
      historyRef.current.push(url)
      if (historyRef.current.length > 50) historyRef.current.shift()
    }
    Router.events.on('routeChangeComplete', onRoute)
    return () => Router.events.off('routeChangeComplete', onRoute)
  }, [])

  // Bootstrap JS
  useEffect(() => {
    import('bootstrap/dist/js/bootstrap.bundle.min.js')
  }, [])

  // Fetch CSRF token
  useEffect(() => {
    axios
      .get('/api/csrf-token')
      .then(r => setCsrfToken(r.data.csrfToken || ''))
      .catch(console.error)
  }, [])

  // Handle native back button (Capacitor)
  useEffect(() => {
    if (!Capacitor.isNativePlatform()) {
      console.log('[App] not on native platform, skipping backButton listener')
      return
    }
    const listener = CapacitorApp.addListener('backButton', () => {
      const hist = historyRef.current
      if (hist.length > 1) {
        hist.pop()
        router.push(hist[hist.length - 1])
      } else {
        CapacitorApp.exitApp()
      }
    })
    return () => listener.remove?.()
  }, [router])

  const isAdmin =
    router.pathname.startsWith('/admin') ||
    router.pathname.startsWith('/dashboard/admin')

  return (
    <AuthProvider>
      <ThemeProvider>
        {isAdmin ? (
          <AdminLayout>
            <Component {...pageProps} csrfToken={csrfToken} />
          </AdminLayout>
        ) : (
          <Component {...pageProps} csrfToken={csrfToken} />
        )}
        <ToastContainer position="top-center" />
      </ThemeProvider>
    </AuthProvider>
  )
}
