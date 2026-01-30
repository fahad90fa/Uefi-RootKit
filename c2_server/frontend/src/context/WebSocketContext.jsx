import { createContext, useContext, useEffect, useState } from 'react'
import { io } from 'socket.io-client'
import { useAuth } from './AuthContext'

const WebSocketContext = createContext(null)

export const useWebSocket = () => {
  const context = useContext(WebSocketContext)
  if (!context) {
    throw new Error('useWebSocket must be used within WebSocketProvider')
  }
  return context
}

export const WebSocketProvider = ({ children }) => {
  const { isAuthenticated, token } = useAuth()
  const [socket, setSocket] = useState(null)
  const [connected, setConnected] = useState(false)
  const [devices, setDevices] = useState([])
  const [beacons, setBeacons] = useState([])
  const [commands, setCommands] = useState([])

  useEffect(() => {
    if (!isAuthenticated || !token) {
      if (socket) {
        socket.disconnect()
        setSocket(null)
        setConnected(false)
      }
      return
    }

    const newSocket = io('https://localhost:5000/c2', {
      auth: {
        token: token
      },
      transports: ['websocket', 'polling'],
      secure: true,
      rejectUnauthorized: false
    })

    newSocket.on('connect', () => {
      console.log('[WS] Connected to C2 server')
      setConnected(true)
    })

    newSocket.on('disconnect', () => {
      console.log('[WS] Disconnected from C2 server')
      setConnected(false)
    })

    newSocket.on('device_update', (data) => {
      console.log('[WS] Device update:', data)
      setDevices(prev => {
        const index = prev.findIndex(d => d.guid === data.device.guid)
        if (index >= 0) {
          const updated = [...prev]
          updated[index] = data.device
          return updated
        }
        return [...prev, data.device]
      })
    })

    newSocket.on('new_beacon', (data) => {
      console.log('[WS] New beacon:', data)
      setBeacons(prev => [data.beacon, ...prev].slice(0, 100))
    })

    newSocket.on('command_update', (data) => {
      console.log('[WS] Command update:', data)
      setCommands(prev => {
        const index = prev.findIndex(c => c.id === data.command.id)
        if (index >= 0) {
          const updated = [...prev]
          updated[index] = data.command
          return updated
        }
        return [data.command, ...prev]
      })
    })

    newSocket.on('error', (error) => {
      console.error('[WS] Error:', error)
    })

    setSocket(newSocket)

    return () => {
      if (newSocket) {
        newSocket.disconnect()
      }
    }
  }, [isAuthenticated, token])

  const emit = (event, data) => {
    if (socket && connected) {
      socket.emit(event, data)
    } else {
      console.error('[WS] Cannot emit - socket not connected')
    }
  }

  const value = {
    socket,
    connected,
    devices,
    beacons,
    commands,
    emit
  }

  return <WebSocketContext.Provider value={value}>{children}</WebSocketContext.Provider>
}
