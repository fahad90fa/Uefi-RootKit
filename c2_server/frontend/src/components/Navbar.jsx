import { useState } from 'react'
import { useNavigate, useLocation } from 'react-router-dom'
import {
  AppBar, Toolbar, Typography, Button, IconButton, Box,
  Menu, MenuItem, Chip, Tooltip
} from '@mui/material'
import {
  Dashboard, Devices, Terminal, Download, AccountTree,
  Settings, ExitToApp, Circle
} from '@mui/icons-material'
import { useAuth } from '../context/AuthContext'
import { useWebSocket } from '../context/WebSocketContext'

export default function Navbar() {
  const navigate = useNavigate()
  const location = useLocation()
  const { user, logout } = useAuth()
  const { connected, devices } = useWebSocket()
  const [anchorEl, setAnchorEl] = useState(null)

  const connectedDevices = devices.filter(d => d.status === 'connected').length
  const totalDevices = devices.length

  const menuItems = [
    { path: '/dashboard', label: 'Dashboard', icon: <Dashboard /> },
    { path: '/devices', label: 'Devices', icon: <Devices /> },
    { path: '/commands', label: 'Commands', icon: <Terminal /> },
    { path: '/exfil', label: 'Exfil Data', icon: <Download /> },
    { path: '/topology', label: 'Topology', icon: <AccountTree /> },
    { path: '/settings', label: 'Settings', icon: <Settings /> },
  ]

  const handleUserMenuOpen = (event) => {
    setAnchorEl(event.currentTarget)
  }

  const handleUserMenuClose = () => {
    setAnchorEl(null)
  }

  const handleLogout = () => {
    logout()
    navigate('/login')
    handleUserMenuClose()
  }

  return (
    <AppBar position="fixed" sx={{ 
      background: 'linear-gradient(90deg, #0a0e27 0%, #151a2f 100%)',
      borderBottom: '1px solid #00ff41',
      boxShadow: '0 0 20px rgba(0, 255, 65, 0.3)'
    }}>
      <Toolbar>
        <Typography 
          variant="h6" 
          component="div" 
          className="neon-text"
          sx={{ 
            flexGrow: 0, 
            mr: 4,
            fontWeight: 700,
            letterSpacing: 2
          }}
        >
          TIER-0 C2
        </Typography>

        <Box sx={{ flexGrow: 1, display: 'flex', gap: 1 }}>
          {menuItems.map((item) => (
            <Button
              key={item.path}
              startIcon={item.icon}
              onClick={() => navigate(item.path)}
              sx={{
                color: location.pathname === item.path ? '#00ff41' : '#666',
                borderBottom: location.pathname === item.path ? '2px solid #00ff41' : 'none',
                borderRadius: 0,
                '&:hover': {
                  color: '#00ff41',
                  background: 'rgba(0, 255, 65, 0.1)',
                }
              }}
            >
              {item.label}
            </Button>
          ))}
        </Box>

        <Box sx={{ display: 'flex', alignItems: 'center', gap: 2 }}>
          <Tooltip title="WebSocket Connection">
            <Chip
              icon={<Circle sx={{ fontSize: 12 }} />}
              label={connected ? 'CONNECTED' : 'DISCONNECTED'}
              size="small"
              color={connected ? 'success' : 'warning'}
              sx={{ 
                fontFamily: 'JetBrains Mono',
                fontWeight: 600,
                fontSize: '0.75rem'
              }}
            />
          </Tooltip>

          <Tooltip title="Active Devices">
            <Chip
              label={`${connectedDevices}/${totalDevices} DEVICES`}
              size="small"
              sx={{ 
                background: 'rgba(0, 255, 65, 0.2)',
                color: '#00ff41',
                fontFamily: 'JetBrains Mono',
                fontWeight: 600,
                fontSize: '0.75rem'
              }}
            />
          </Tooltip>

          <Button
            onClick={handleUserMenuOpen}
            sx={{ 
              color: '#00ff41',
              border: '1px solid #00ff41',
              '&:hover': {
                background: 'rgba(0, 255, 65, 0.1)',
              }
            }}
          >
            {user?.username || 'OPERATOR'}
          </Button>
          <Menu
            anchorEl={anchorEl}
            open={Boolean(anchorEl)}
            onClose={handleUserMenuClose}
            PaperProps={{
              sx: {
                background: '#151a2f',
                border: '1px solid #00ff41',
                boxShadow: '0 0 20px rgba(0, 255, 65, 0.3)',
              }
            }}
          >
            <MenuItem onClick={() => { navigate('/settings'); handleUserMenuClose(); }}>
              <Settings sx={{ mr: 1 }} /> Settings
            </MenuItem>
            <MenuItem onClick={handleLogout}>
              <ExitToApp sx={{ mr: 1 }} /> Logout
            </MenuItem>
          </Menu>
        </Box>
      </Toolbar>
    </AppBar>
  )
}
